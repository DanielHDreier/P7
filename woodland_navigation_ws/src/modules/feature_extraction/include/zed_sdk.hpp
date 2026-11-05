#pragma once

#include <cstdint>

#include <opencv2/core.hpp>
#include <popsift/popsift.h>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/camera_info.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <sl/Camera.hpp>

#include "woodland_navigation/msg/feature_keypoints.hpp"

using FeatureMsg = woodland_navigation::msg::FeatureKeypoints;

struct Frame
{
    cv::Mat gray;
    cv::Mat depth;
    int64_t stamp_ns = 0;
};

void captureLoop(
    sl::Camera &zed,
    rclcpp::Node::SharedPtr node,
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr image_pub,
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr depth_pub,
    rclcpp::Publisher<sensor_msgs::msg::CameraInfo>::SharedPtr camera_info_pub,
    sensor_msgs::msg::CameraInfo camera_info,
    bool playback);

void extract(
    PopSift &sift,
    const Frame &frame,
    FeatureMsg &message,
    float fx,
    float fy,
    float cx,
    float cy);
