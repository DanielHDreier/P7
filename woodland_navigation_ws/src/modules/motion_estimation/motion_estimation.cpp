#include "motion_estimation.hpp"

#include <algorithm>
#include <opencv2/calib3d.hpp>
#include <opencv2/core.hpp>
#include <opencv2/features2d.hpp>
#include <rclcpp/rclcpp.hpp>

#include "woodland_navigation/msg/feature_keypoints.hpp"
#include "woodland_navigation/msg/motion_estimate.hpp"

namespace
{
using FeatureMsg = woodland_navigation::msg::FeatureKeypoints;
using MotionMsg = woodland_navigation::msg::MotionEstimate;

class MotionEstimationNode final : public rclcpp::Node
{
public:
    MotionEstimationNode()
        : Node("motion_estimation")
    {
        fx_ = declare_parameter<double>("fx", 1.0);
        fy_ = declare_parameter<double>("fy", 1.0);
        cx_ = declare_parameter<double>("cx", 0.0);
        cy_ = declare_parameter<double>("cy", 0.0);
        publisher_ = create_publisher<MotionMsg>("motion_estimate", 10);
        subscription_ = create_subscription<FeatureMsg>(
            "feature",
            10,
            std::bind(&MotionEstimationNode::featureCallback, this, std::placeholders::_1));
    }

private:
    void featureCallback(const FeatureMsg::SharedPtr message)
    {
        if (previous_ != nullptr)
        {
            const double current_time = message->header.stamp.sec +
                                         message->header.stamp.nanosec * 1e-9;
            const double previous_time = previous_->header.stamp.sec +
                                          previous_->header.stamp.nanosec * 1e-9;
            const MotionEstimation::MotionOutput estimate =
                MotionEstimation::estimateMotion(
                    previous_->x_3d,
                    previous_->y_3d,
                    previous_->z_3d,
                    previous_->descriptors,
                    static_cast<int>(previous_->descriptor_rows),
                    static_cast<int>(previous_->descriptor_cols),
                    message->x,
                    message->y,
                    message->z_3d,
                    message->descriptors,
                    static_cast<int>(message->descriptor_rows),
                    static_cast<int>(message->descriptor_cols),
                    previous_time,
                    current_time,
                    fx_,
                    fy_,
                    cx_,
                    cy_);
            publishEstimate(*message, estimate);
        }
        previous_ = message;
    }

    void publishEstimate(
        const FeatureMsg &source,
        const MotionEstimation::MotionOutput &estimate)
    {
        MotionMsg message;
        message.header = source.header;
        message.dx = estimate.dx;
        message.dy = estimate.dy;
        message.dz = estimate.dz;
        message.vx = estimate.vx;
        message.vy = estimate.vy;
        message.vz = estimate.vz;
        message.t_start = estimate.t_start;
        message.t_end = estimate.t_end;
        message.inlier_count = static_cast<uint32_t>(estimate.inlier_count);
        message.valid = estimate.valid;
        std::copy(
            estimate.covariance.begin(),
            estimate.covariance.end(),
            message.covariance.begin());
        publisher_->publish(message);
    }

    double fx_;
    double fy_;
    double cx_;
    double cy_;
    FeatureMsg::SharedPtr previous_;
    rclcpp::Publisher<MotionMsg>::SharedPtr publisher_;
    rclcpp::Subscription<FeatureMsg>::SharedPtr subscription_;
};
}

namespace MotionEstimation
{
MotionOutput estimateMotion(
    const std::vector<float> &previous_x,
    const std::vector<float> &previous_y,
    const std::vector<float> &previous_z,
    const std::vector<float> &previous_descriptors,
    int previous_descriptor_rows,
    int previous_descriptor_cols,
    const std::vector<float> &current_x,
    const std::vector<float> &current_y,
    const std::vector<float> &current_z,
    const std::vector<float> &current_descriptors,
    int descriptor_rows,
    int descriptor_cols,
    double previous_time,
    double current_time,
    double fx,
    double fy,
    double cx,
    double cy)
{
    MotionOutput output;
    output.t_start = previous_time;
    output.t_end = current_time;
    const double dt = current_time - previous_time;
    if (dt <= 0.0 || previous_descriptor_rows <= 0 ||
        previous_descriptor_cols != 128 || descriptor_rows <= 0 ||
        descriptor_cols != 128 ||
        previous_descriptors.size() !=
            static_cast<std::size_t>(previous_descriptor_rows * previous_descriptor_cols) ||
        current_descriptors.size() !=
            static_cast<std::size_t>(descriptor_rows * descriptor_cols))
    {
        return output;
    }

    const std::size_t previous_count =
        std::min({previous_x.size(), previous_y.size(), previous_z.size()});
    const std::size_t current_count =
        std::min({current_x.size(), current_y.size(), current_z.size()});
    if (previous_count < 6 || current_count < 6 || fx <= 0.0 || fy <= 0.0)
    {
        return output;
    }

    cv::Mat previous_descriptor_mat(
        previous_descriptor_rows,
        previous_descriptor_cols,
        CV_32F,
        const_cast<float *>(previous_descriptors.data()));
    cv::Mat current_descriptor_mat(
        descriptor_rows,
        descriptor_cols,
        CV_32F,
        const_cast<float *>(current_descriptors.data()));
    cv::BFMatcher matcher(cv::NORM_L2);
    std::vector<std::vector<cv::DMatch>> matches;
    matcher.knnMatch(current_descriptor_mat, previous_descriptor_mat, matches, 2);
    std::vector<cv::Point3f> object_points;
    std::vector<cv::Point2f> image_points;
    for (const auto &match : matches)
    {
        if (match.size() < 2 || match[0].distance >= 0.75f * match[1].distance)
        {
            continue;
        }
        const int index = match[0].queryIdx;
        if (static_cast<std::size_t>(index) >= current_count ||
            static_cast<std::size_t>(match[0].trainIdx) >= previous_count)
        {
            continue;
        }
        object_points.emplace_back(
            previous_x[match[0].trainIdx],
            previous_y[match[0].trainIdx],
            previous_z[match[0].trainIdx]);
        image_points.emplace_back(
            current_x[index],
            current_y[index]);
    }
    if (object_points.size() < 6)
    {
        return output;
    }

    cv::Mat rotation;
    cv::Mat translation;
    cv::Mat inliers;
    const cv::Mat camera_matrix =
        (cv::Mat_<double>(3, 3) << fx, 0.0, cx, 0.0, fy, cy, 0.0, 0.0, 1.0);
    const bool solved = cv::solvePnPRansac(
        object_points,
        image_points,
        camera_matrix,
        cv::noArray(),
        rotation,
        translation,
        false,
        100,
        3.0,
        0.99,
        inliers,
        cv::SOLVEPNP_EPNP);
    if (!solved || inliers.rows < 6)
    {
        return output;
    }

    output.dx = translation.at<double>(0);
    output.dy = translation.at<double>(1);
    output.dz = translation.at<double>(2);
    output.vx = output.dx / dt;
    output.vy = output.dy / dt;
    output.vz = output.dz / dt;
    output.inlier_count = static_cast<std::size_t>(inliers.rows);
    output.valid = true;
    output.covariance.fill(0.0);
    for (int index = 0; index < 6; ++index)
    {
        output.covariance[index * 6 + index] =
            1.0 / static_cast<double>(output.inlier_count);
    }
    return output;
}
}

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<MotionEstimationNode>());
    rclcpp::shutdown();
    return 0;
}
