// ZED HD720 (left gray + depth) -> GPU SIFT (PopSift) -> keypoints with valid depth on "feature"
#include "zed_sdk.hpp"

#include <opencv2/opencv.hpp>
#include <popsift/popsift.h>
#include <popsift/features.h>
#include <popsift/sift_conf.h>

#include <sensor_msgs/image_encodings.hpp>

#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

constexpr float kMaxRange = 20.0f;       // max valid depth (m), also the scan range
constexpr float kMaxFeatureDepth = 10.0f; // max depth of VO features (m); stereo error grows with z^2
constexpr float kPeakThreshold = 0.01f;  // SIFT contrast threshold; raise for fewer/faster features
constexpr int kMaxFeatures = 1000;       // keypoints published per frame
constexpr int kExtremaBudget = 1000;     // extrema PopSift keeps before the depth filter
constexpr int kDescLen = 128;
constexpr bool kUpsample = false; // false = native 1280x720, true = 2x first octave (slower)
const int CameraFps = 15;

std::vector<double> cameraFrameToIMU(double theta, bool is_camera_left = true) // Not implemented yet
{
    theta = (-theta + 90.0) * M_PI / 180.0;
    const double trans[3] = {-0.045, 0.0, -0.1765}; // camera -> IMU translation, IMU frame orientation
    return {trans[0] * cos(theta) + trans[2] * sin(theta), 0,
            trans[0] * sin(theta) - trans[2] * cos(theta)};
}

std::mutex mtx;
std::condition_variable cond;
Frame shared;
bool fresh = false;
std::atomic<bool> running{true};
std::atomic<bool> camera_lost{false};

sensor_msgs::msg::Image makeDepthImage(
    const cv::Mat &depth,
    const rclcpp::Time &stamp)
{
    sensor_msgs::msg::Image image;
    image.header.stamp = stamp;
    image.header.frame_id = "zed_left_camera_optical_frame";
    image.height = static_cast<uint32_t>(depth.rows);
    image.width = static_cast<uint32_t>(depth.cols);
    image.encoding = sensor_msgs::image_encodings::TYPE_32FC1;
    image.is_bigendian = false;
    image.step = static_cast<uint32_t>(depth.cols * sizeof(float));
    image.data.resize(static_cast<std::size_t>(image.step) * image.height);
    for (int row = 0; row < depth.rows; ++row)
    {
        std::memcpy(
            image.data.data() + static_cast<std::size_t>(row) * image.step,
            depth.ptr<float>(row),
            image.step);
    }
    return image;
}

void captureLoop(
    sl::Camera &zed,
    rclcpp::Node::SharedPtr node,
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr depth_pub,
    rclcpp::Publisher<sensor_msgs::msg::CameraInfo>::SharedPtr camera_info_pub,
    sensor_msgs::msg::CameraInfo camera_info,
    bool playback)
{
    sl::Mat g, d;
    Frame f;
    auto next = Clock::now();
    auto last_success = Clock::now();
    while (running && rclcpp::ok())
    {
        const auto err = zed.grab();
        if (err == sl::ERROR_CODE::END_OF_SVOFILE_REACHED)
        {
            zed.setSVOPosition(0);
            continue;
        }
        if (err != sl::ERROR_CODE::SUCCESS)
        {
            RCLCPP_WARN_THROTTLE(node->get_logger(), *node->get_clock(), 1000,
                                 "ZED grab failed: %s", sl::toString(err).c_str());
            // Camera dropped off USB (or stopped delivering frames): exit so the
            // launch file respawns the node and it re-opens the camera.
            if (!playback && Clock::now() - last_success > 3s)
            {
                RCLCPP_ERROR(node->get_logger(),
                             "No frames from ZED for 3 s (%s); exiting so the node restarts. "
                             "Check `lsusb -t`: the ZED must be on the USB 3 bus (5000M).",
                             sl::toString(err).c_str());
                camera_lost = true;
                running = false;
                break;
            }
            std::this_thread::sleep_for(5ms);
            continue;
        }
        last_success = Clock::now();

        // Stamp with the image's exposure time, not the time grab() returned, so
        // grab/depth latency jitter does not leak into the VO velocity. The ZED
        // clock is system time, the same as ROS time without use_sim_time; fall
        // back to now() for SVO playback or if the two clocks disagree.
        const int64_t host_ns = node->now().nanoseconds();
        f.stamp_ns = host_ns;
        if (!playback)
        {
            const int64_t image_ns = static_cast<int64_t>(
                zed.getTimestamp(sl::TIME_REFERENCE::IMAGE).getNanoseconds());
            if (image_ns > 0 && std::llabs(host_ns - image_ns) < 500000000LL)
                f.stamp_ns = image_ns;
            else
                RCLCPP_WARN_THROTTLE(node->get_logger(), *node->get_clock(), 5000,
                                     "ZED image timestamp is %.3f s from ROS time; using ROS time",
                                     (host_ns - image_ns) * 1e-9);
        }
        zed.retrieveImage(g, sl::VIEW::LEFT_GRAY, sl::MEM::CPU); // grayscale straight from the SDK
        zed.retrieveMeasure(d, sl::MEASURE::DEPTH, sl::MEM::CPU);
        cv::Mat((int)g.getHeight(), (int)g.getWidth(), CV_8UC1,
                g.getPtr<sl::uchar1>(sl::MEM::CPU), g.getStepBytes(sl::MEM::CPU))
            .copyTo(f.gray);
        cv::Mat((int)d.getHeight(), (int)d.getWidth(), CV_32FC1,
                d.getPtr<sl::float1>(sl::MEM::CPU), d.getStepBytes(sl::MEM::CPU))
            .copyTo(f.depth);
        const rclcpp::Time stamp(f.stamp_ns, RCL_ROS_TIME);
        depth_pub->publish(makeDepthImage(f.depth, stamp));
        camera_info.header.stamp = stamp;
        camera_info_pub->publish(camera_info);
        {
            std::lock_guard<std::mutex> lk(mtx);
            std::swap(shared, f);
            fresh = true;
        }
        cond.notify_one();
        if (playback)
            std::this_thread::sleep_until(next += 33ms); // SVO: ~30 Hz
    }
    cond.notify_all();
}

// GPU SIFT, then keep only keypoints with valid depth (PopSift has no mask input)
void extract(
    PopSift &sift,
    const Frame &f,
    FeatureMsg &m,
    float fx,
    float fy,
    float cx,
    float cy)
{
    SiftJob *job = sift.enqueue(f.gray.cols, f.gray.rows, f.gray.data);
    popsift::FeaturesHost *host = job->getHost(); // blocks until the GPU is done
    delete job;

    m.fx = fx;
    m.fy = fy;
    m.cx = cx;
    m.cy = cy;
    m.descriptors.reserve(kMaxFeatures * kDescLen);
    m.x_3d.reserve(kMaxFeatures);
    m.y_3d.reserve(kMaxFeatures);
    m.z_3d.reserve(kMaxFeatures);
    const popsift::Feature *list = host->getFeatures();
    int kept = 0;
    for (int i = 0; i < host->getFeatureCount() && kept < kMaxFeatures; ++i)
    {
        const popsift::Feature &ft = list[i];
        const int x = std::clamp((int)std::lround(ft.xpos), 0, f.depth.cols - 1);
        const int y = std::clamp((int)std::lround(ft.ypos), 0, f.depth.rows - 1);
        const float z = f.depth.at<float>(y, x);
        if (!(std::isfinite(z) && z > 0.0f && z < kMaxFeatureDepth))
            continue;

        for (int o = 0; o < ft.num_ori && kept < kMaxFeatures; ++o, ++kept) // one keypoint per orientation
        {
            float deg = ft.orientation[o] * 180.0f / (float)M_PI;
            if (deg < 0.0f)
                deg += 360.0f;
            m.x.push_back(ft.xpos);
            m.y.push_back(ft.ypos);
            m.size.push_back(ft.sigma * 2.0f);
            m.angle.push_back(deg);
            m.response.push_back(0.0f); // PopSift reports no response
            m.x_3d.push_back((ft.xpos - cx) * z / fx);
            m.y_3d.push_back((ft.ypos - cy) * z / fy);
            m.z_3d.push_back(z);
            m.descriptors.insert(m.descriptors.end(), ft.desc[o]->features, ft.desc[o]->features + kDescLen);
        }
    }
    delete host;
    m.descriptor_rows = kept;
    m.descriptor_cols = kept ? kDescLen : 0;
}

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    auto node = rclcpp::Node::make_shared("feature_publisher");
    auto pub = node->create_publisher<FeatureMsg>("feature", 10);
    auto depth_pub = node->create_publisher<sensor_msgs::msg::Image>(
        "depth/image_rect_raw", rclcpp::QoS(1).reliable());
    auto camera_info_pub = node->create_publisher<sensor_msgs::msg::CameraInfo>(
        "depth/camera_info", rclcpp::QoS(1).reliable());

    const char *svo = std::getenv("ZED_SVO_PATH");
    const bool playback = svo && *svo;
    sl::Camera zed;
    sl::InitParameters ip;
    ip.depth_mode = sl::DEPTH_MODE::PERFORMANCE;
    ip.coordinate_units = sl::UNIT::METER;
    ip.depth_maximum_distance = kMaxRange;
    ip.depth_stabilization = 0;
    if (playback)
        ip.input.setFromSVOFile(svo);
    else
    {
        ip.camera_resolution = sl::RESOLUTION::HD720;
        ip.camera_fps = CameraFps;
    }

    if (const auto e = zed.open(ip); e != sl::ERROR_CODE::SUCCESS)
    {
        RCLCPP_ERROR(node->get_logger(), "Failed to open %s: %s",
                     playback ? "SVO file" : "ZED camera", sl::toString(e).c_str());
        rclcpp::shutdown();
        return 1;
    }
    const auto res = zed.getCameraInformation().camera_configuration.resolution;
    const auto &camera = zed.getCameraInformation().camera_configuration.calibration_parameters.left_cam;
    sensor_msgs::msg::CameraInfo camera_info;
    camera_info.header.frame_id = "zed_left_camera_optical_frame";
    camera_info.width = res.width;
    camera_info.height = res.height;
    camera_info.distortion_model = "plumb_bob";
    camera_info.d.assign(5, 0.0);
    camera_info.k = {
        camera.fx, 0.0, camera.cx,
        0.0, camera.fy, camera.cy,
        0.0, 0.0, 1.0,
    };
    camera_info.p = {
        camera.fx, 0.0, camera.cx, 0.0,
        0.0, camera.fy, camera.cy, 0.0,
        0.0, 0.0, 1.0, 0.0,
    };
    RCLCPP_INFO(node->get_logger(), "ZED opened (%dx%d). Publishing features...", (int)res.width, (int)res.height);

    popsift::Config cfg;
    cfg.setLevels(3);
    cfg.setThreshold(kPeakThreshold);
    cfg.setEdgeLimit(10.0f);
    cfg.setDownsampling(kUpsample ? -1.0f : 0.0f);
    cfg.setNormMode(popsift::Config::Classic);
    cfg.setFilterMaxExtrema(kExtremaBudget);
    cfg.setFilterSorting(popsift::Config::LargestScaleFirst);
    PopSift sift(cfg, popsift::Config::ExtractingMode, PopSift::ByteImages);
    sift.init(0, (int)res.width, (int)res.height);

    const char *display = std::getenv("DISPLAY");
    bool preview = display && *display;
    if (preview)
        cv::namedWindow("ZED features", cv::WINDOW_NORMAL);

    std::thread capture([&]
                        {
                            captureLoop(
                                zed,
                                node,
                                depth_pub,
                                camera_info_pub,
                                camera_info,
                                playback);
                        });

    Frame f;
    int n = 0;
    std::size_t frames = 0;
    const auto t0 = Clock::now();
    while (rclcpp::ok() && running)
    {
        rclcpp::spin_some(node);
        {
            std::unique_lock<std::mutex> lk(mtx);
            if (!cond.wait_for(lk, 100ms, []
                               { return fresh; }))
                continue;
            std::swap(f, shared);
            fresh = false;
        }

        FeatureMsg m;
        m.header.stamp = rclcpp::Time(f.stamp_ns, RCL_ROS_TIME);
        m.header.frame_id = "zed_left_camera_frame";
        extract(sift, f, m, camera.fx, camera.fy, camera.cx, camera.cy);
        pub->publish(m);

        if (preview)
        {
            try
            {
                if (++n % 3 == 0) // downscaled gray preview, every 3rd frame
                {
                    cv::Mat small, bgr;
                    cv::resize(f.gray, small, cv::Size(), 0.5, 0.5, cv::INTER_AREA);
                    cv::cvtColor(small, bgr, cv::COLOR_GRAY2BGR);
                    for (std::size_t i = 0; i < m.x.size(); ++i)
                        cv::circle(bgr, cv::Point(m.x[i] * 0.5, m.y[i] * 0.5), 3, cv::Scalar(0, 255, 0), 1);
                    cv::imshow("ZED features", bgr);
                }
                if (cv::waitKey(1) == 27)
                    break;
            }
            catch (const cv::Exception &)
            {
                preview = false;
            }
        }

        if (++frames % 30 == 0)
        {
            RCLCPP_INFO(node->get_logger(), "FPS: %.2f",
                        frames / std::chrono::duration<double>(Clock::now() - t0).count());
        }
    }

    running = false;
    cond.notify_all();
    capture.join();
    sift.uninit(0);
    zed.close();
    rclcpp::shutdown();
    return camera_lost ? 2 : 0;
}
