// Input: Stereo camera image

#include <opencv2/opencv.hpp>
#include <sl/Camera.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

struct FeatureResult
{
    std::vector<cv::KeyPoint> features;
    cv::Mat descriptors;
    std::vector<cv::Point3f> points3d;
};

struct ImageData
{
    cv::Mat gray;
    cv::Mat color;
    cv::Mat depth;
};

std::vector<double> cameraFrameToIMU(double theta, bool is_camera_left = true)
{
    theta = (-theta + 90.0) * M_PI / 180.0;

    // Camera lens y offset from the center of the camera
    const double camera_d = 0.06;
    const double lens_offset = is_camera_left ? camera_d : -camera_d;

    // Z offset from rotation point to camera (no x offset and y has no effect)
    const double d_z = 0.028;

    // Simple translation from camera to IMU with IMU frame orientaion
    const double trans[3] = {-0.045, 0.0, -0.1765};

    // Translation vector from camera frame to IMU frame, using the camera's rotated frame
    std::vector<double> translation = {trans[0] * cos(theta) + trans[2] * sin(theta),
                                       0,
                                       trans[0] * sin(theta) - trans[2] * cos(theta)};

    return translation;
}

ImageData getImage(sl::Camera &zed)
{
    sl::Mat zed_img, zed_depth;
    cv::Mat gray_img, color_img, depth;

    if (zed.grab() == sl::ERROR_CODE::SUCCESS)
    {
        zed.retrieveImage(zed_img, sl::VIEW::LEFT);
        zed.retrieveMeasure(zed_depth, sl::MEASURE::DEPTH);

        color_img = cv::Mat(zed_img.getHeight(), zed_img.getWidth(), CV_8UC4, zed_img.getPtr<sl::uchar1>(sl::MEM::CPU));
        cv::cvtColor(color_img, gray_img, cv::COLOR_BGRA2GRAY);

        depth = cv::Mat(zed_depth.getHeight(), zed_depth.getWidth(), CV_32FC1, zed_depth.getPtr<sl::float1>(sl::MEM::CPU));
    }

    return {gray_img, color_img, depth};
}

FeatureResult getFeatures(
    int kMax,
    sl::Camera &zed,
    const sl::CalibrationParameters &calibration)
{
    ImageData image = getImage(zed);
    if (image.gray.empty() || image.depth.empty())
    {
        return {};
    }

    const cv::Ptr<cv::SIFT> sift = cv::SIFT::create(kMax);
    FeatureResult result;
    sift->detectAndCompute(image.gray, cv::noArray(), result.features, result.descriptors);

    // Convert 2D keypoints to 3D points using depth variable
    result.points3d.reserve(result.features.size());
    for (const cv::KeyPoint &keypoint : result.features)
    {
        const int x = std::clamp(static_cast<int>(keypoint.pt.x), 0, image.depth.cols - 1);
        const int y = std::clamp(static_cast<int>(keypoint.pt.y), 0, image.depth.rows - 1);
        const float value = image.depth.at<float>(y, x);
        if (std::isfinite(value) && value > 0.0f)
        {
            result.points3d.emplace_back(
                static_cast<float>((keypoint.pt.x - calibration.left_cam.cx) *
                                   value / calibration.left_cam.fx),
                static_cast<float>((keypoint.pt.y - calibration.left_cam.cy) *
                                   value / calibration.left_cam.fy),
                value);
        }
    }

    return result;
}

int main()
{
    sl::Camera zed;
    sl::InitParameters init_params;
    init_params.depth_mode = sl::DEPTH_MODE::NEURAL;
    init_params.coordinate_units = sl::UNIT::METER;

    if (zed.open(init_params) != sl::ERROR_CODE::SUCCESS)
    {
        std::cerr << "Failed to connect to ZED camera" << std::endl;
        return 1;
    }

    const sl::CameraInformation camera_info = zed.getCameraInformation();
    const FeatureResult result =
        getFeatures(
            100,
            zed,
            camera_info.camera_configuration.calibration_parameters);
    std::cout << "Features detected: " << result.features.size() << std::endl;
    std::cout << "Valid 3D points: " << result.points3d.size() << std::endl;
}
