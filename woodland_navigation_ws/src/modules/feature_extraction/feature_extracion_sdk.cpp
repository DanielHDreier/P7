// ZED HD720 (left gray + depth) -> GPU SIFT (PopSift) -> keypoints with valid depth on "feature"
#include "zed_sdk.hpp"

#include <opencv2/opencv.hpp>
#include <popsift/popsift.h>
#include <popsift/features.h>
#include <popsift/sift_conf.h>

#include <sensor_msgs/msg/point_cloud2.hpp>
#include <sensor_msgs/point_cloud2_iterator.hpp>

#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <thread>

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

constexpr float kMaxRange = 20.0f;      // max valid depth (m)
constexpr float kPeakThreshold = 0.04f; // SIFT contrast threshold; raise for fewer/faster features
constexpr int kMaxFeatures = 300;       // keypoints published per frame
constexpr int kExtremaBudget = 300;     // extrema PopSift keeps before the depth filter
constexpr int kDescLen = 128;
constexpr bool kUpsample = false; // false = native 1280x720, true = 2x first octave (slower)
constexpr int kCloudWidth = 320;
constexpr int kCloudHeight = 180;
constexpr int kCloudPeriodFrames = 3;
const int CameraFps = 30;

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

sensor_msgs::msg::PointCloud2 makePointCloud(
    const Frame &frame,
    const rclcpp::Time &stamp)
{
    sensor_msgs::msg::PointCloud2 cloud;
    cloud.header.stamp = stamp;
    cloud.header.frame_id = "zed_left_camera_optical_frame";
    cloud.height = 1;
    cloud.is_dense = true;
    std::size_t point_count = 0;
    for (int y = 0; y < frame.xyz.rows; ++y)
    {
        for (int x = 0; x < frame.xyz.cols; ++x)
        {
            const cv::Vec4f point = frame.xyz.at<cv::Vec4f>(y, x);
            if (std::isfinite(point[0]) && std::isfinite(point[1]) &&
                std::isfinite(point[2]) && point[2] > 0.0f &&
                point[2] < kMaxRange)
            {
                ++point_count;
            }
        }
    }
    sensor_msgs::PointCloud2Modifier modifier(cloud);
    modifier.setPointCloud2FieldsByString(1, "xyz");
    modifier.resize(point_count);
    sensor_msgs::PointCloud2Iterator<float> x(cloud, "x");
    sensor_msgs::PointCloud2Iterator<float> y(cloud, "y");
    sensor_msgs::PointCloud2Iterator<float> z(cloud, "z");
    for (int row = 0; row < frame.xyz.rows; ++row)
    {
        for (int column = 0; column < frame.xyz.cols; ++column)
        {
            const cv::Vec4f point = frame.xyz.at<cv::Vec4f>(row, column);
            if (std::isfinite(point[0]) && std::isfinite(point[1]) &&
                std::isfinite(point[2]) && point[2] > 0.0f &&
                point[2] < kMaxRange)
            {
                *x = point[0];
                *y = point[1];
                *z = point[2];
                ++x;
                ++y;
                ++z;
            }
        }
    }
    return cloud;
}

void captureLoop(
    sl::Camera &zed,
    rclcpp::Node::SharedPtr node,
    rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr cloud_pub,
    bool playback)
{
    sl::Mat g, d, xyz;
    Frame f;
    auto next = Clock::now();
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
            std::this_thread::sleep_for(5ms);
            continue;
        }

        f.stamp_ns = node->now().nanoseconds();
        zed.retrieveImage(g, sl::VIEW::LEFT_GRAY, sl::MEM::CPU); // grayscale straight from the SDK
        zed.retrieveMeasure(d, sl::MEASURE::DEPTH, sl::MEM::CPU);
        zed.retrieveMeasure(
            xyz,
            sl::MEASURE::XYZ,
            sl::MEM::CPU,
            sl::Resolution(kCloudWidth, kCloudHeight));
        cv::Mat((int)g.getHeight(), (int)g.getWidth(), CV_8UC1,
                g.getPtr<sl::uchar1>(sl::MEM::CPU), g.getStepBytes(sl::MEM::CPU))
            .copyTo(f.gray);
        cv::Mat((int)d.getHeight(), (int)d.getWidth(), CV_32FC1,
                d.getPtr<sl::float1>(sl::MEM::CPU), d.getStepBytes(sl::MEM::CPU))
            .copyTo(f.depth);
        cv::Mat(
            (int)xyz.getHeight(),
            (int)xyz.getWidth(),
            CV_32FC4,
            xyz.getPtr<sl::float4>(sl::MEM::CPU),
            xyz.getStepBytes(sl::MEM::CPU))
            .copyTo(f.xyz);
        static int cloud_frame = 0;
        if (++cloud_frame % kCloudPeriodFrames == 0)
        {
            cloud_pub->publish(makePointCloud(f, rclcpp::Time(f.stamp_ns, RCL_ROS_TIME)));
        }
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
        if (!(std::isfinite(z) && z > 0.0f && z < kMaxRange))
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
    auto cloud_pub =
        node->create_publisher<sensor_msgs::msg::PointCloud2>("points", rclcpp::QoS(1).best_effort());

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

    std::thread capture(captureLoop, std::ref(zed), node, cloud_pub, playback);

    Frame f;
    int n = 0;
    std::size_t frames = 0;
    const auto t0 = Clock::now();
    while (rclcpp::ok())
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
    return 0;
}