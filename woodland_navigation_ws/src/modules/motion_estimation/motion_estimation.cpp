#include "motion_estimation.hpp"

#include <Eigen/Geometry>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <opencv2/calib3d.hpp>
#include <opencv2/core.hpp>
#include <opencv2/features2d.hpp>
#include "nav_msgs/msg/odometry.hpp"
#include <rclcpp/rclcpp.hpp>

#include "woodland_navigation/msg/feature_keypoints.hpp"
#include "woodland_navigation/msg/visual_odometry_increment.hpp"

namespace
{
using FeatureMsg = woodland_navigation::msg::FeatureKeypoints;
using IncrementMsg = woodland_navigation::msg::VisualOdometryIncrement;
using OdometryMsg = nav_msgs::msg::Odometry;

// Frame-to-frame PnP motion is converted into base_link motion:
//   T_cc = [R, t]^-1           pose of the current camera in the previous camera frame
//   T_b  = T_bc * T_cc * T_bc^-1  pose of the current base_link in the previous one
// and accumulated as C_k = C_{k-1} * T_b (Eq 5).
class MotionEstimationNode final : public rclcpp::Node
{
public:
    MotionEstimationNode()
        : Node("motion_estimation")
    {
        // Same camera mounting as the base_link -> zed_left_camera_optical_frame
        // static transform in sensors.launch.py (static_transform_publisher
        // order: x y z yaw pitch roll).
        const double camera_x = declare_parameter<double>("camera_x", 0.0);
        const double camera_y = declare_parameter<double>("camera_y", 0.0);
        const double camera_z = declare_parameter<double>("camera_z", 0.0);
        const double camera_yaw = declare_parameter<double>("camera_yaw", -M_PI / 2.0);
        const double camera_pitch = declare_parameter<double>("camera_pitch", 0.0);
        const double camera_roll = declare_parameter<double>("camera_roll", -M_PI / 2.0);
        pose_covariance_ = declare_parameter<double>("pose_covariance", 1.0);
        twist_covariance_ = declare_parameter<double>("twist_covariance", 0.1);
        debug_motion_ = declare_parameter<bool>("debug_motion", false);
        const Eigen::Vector3d camera_translation(camera_x, camera_y, camera_z);
        if (!(pose_covariance_ > 0.0) || !(twist_covariance_ > 0.0) ||
            !std::isfinite(pose_covariance_) || !std::isfinite(twist_covariance_) ||
            !camera_translation.allFinite() || !std::isfinite(camera_yaw) ||
            !std::isfinite(camera_pitch) || !std::isfinite(camera_roll))
        {
            throw std::invalid_argument(
                "camera extrinsics must be finite and covariances must be positive");
        }

        base_from_camera_.setIdentity();
        base_from_camera_.linear() =
            (Eigen::AngleAxisd(camera_yaw, Eigen::Vector3d::UnitZ()) *
             Eigen::AngleAxisd(camera_pitch, Eigen::Vector3d::UnitY()) *
             Eigen::AngleAxisd(camera_roll, Eigen::Vector3d::UnitX()))
                .toRotationMatrix();
        base_from_camera_.translation() = camera_translation;
        pose_.setIdentity();

        publisher_ = create_publisher<OdometryMsg>("/visual_odom", 10);
        increment_publisher_ =
            create_publisher<IncrementMsg>("/visual_odom/increment", rclcpp::QoS(10).reliable());
        subscription_ = create_subscription<FeatureMsg>(
            "/feature",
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
                    message->fx,
                    message->fy,
                    message->cx,
                    message->cy);
            publishEstimate(*message, *previous_, estimate);
        }
        previous_ = message;
    }

    void publishEstimate(
        const FeatureMsg &source,
        const FeatureMsg &previous,
        const MotionEstimation::MotionOutput &estimate)
    {
        const double dt = estimate.t_end - estimate.t_start;
        Eigen::Isometry3d current_from_previous = Eigen::Isometry3d::Identity();
        current_from_previous.linear() =
            Eigen::Map<const Eigen::Matrix<double, 3, 3, Eigen::RowMajor>>(
                estimate.rotation.data());
        current_from_previous.translation() =
            Eigen::Vector3d(estimate.dx, estimate.dy, estimate.dz);
        if (!estimate.valid || !(dt > 0.0) ||
            !current_from_previous.matrix().allFinite())
        {
            return;
        }

        // Pose of the current base_link frame in the previous base_link frame.
        const Eigen::Isometry3d body_motion =
            base_from_camera_ * current_from_previous.inverse() *
            base_from_camera_.inverse();
        const Eigen::Matrix3d delta_rotation = body_motion.linear();
        const Eigen::Quaterniond delta_quaternion(delta_rotation);
        // Base-origin velocity in the current base_link frame.
        const Eigen::Vector3d velocity =
            delta_rotation.transpose() * body_motion.translation() / dt;
        const Eigen::AngleAxisd delta_angle_axis(delta_quaternion);
        const Eigen::Vector3d angular_velocity =
            delta_angle_axis.axis() * delta_angle_axis.angle() / dt;

        pose_ = pose_ * body_motion;  // Eq 5: C_k = C_{k-1} T_k
        pose_.linear() = Eigen::Quaterniond(pose_.linear()).normalized().toRotationMatrix();

        IncrementMsg increment;
        increment.header = source.header;
        increment.header.frame_id = "base_link";
        increment.previous_stamp = previous.header.stamp;
        for (int axis = 0; axis < 3; ++axis)
        {
            increment.velocity[static_cast<std::size_t>(axis)] = velocity(axis);
        }
        increment.delta_rotation = {
            delta_quaternion.w(), delta_quaternion.x(),
            delta_quaternion.y(), delta_quaternion.z()};
        increment.inlier_count = static_cast<uint32_t>(estimate.inlier_count);
        increment_publisher_->publish(increment);

        OdometryMsg odometry;
        odometry.header = source.header;
        odometry.header.frame_id = "odom";
        odometry.child_frame_id = "base_link";
        const Eigen::Quaterniond orientation(pose_.linear());
        odometry.pose.pose.position.x = pose_.translation().x();
        odometry.pose.pose.position.y = pose_.translation().y();
        odometry.pose.pose.position.z = pose_.translation().z();
        odometry.pose.pose.orientation.w = orientation.w();
        odometry.pose.pose.orientation.x = orientation.x();
        odometry.pose.pose.orientation.y = orientation.y();
        odometry.pose.pose.orientation.z = orientation.z();
        odometry.twist.twist.linear.x = velocity.x();
        odometry.twist.twist.linear.y = velocity.y();
        odometry.twist.twist.linear.z = velocity.z();
        odometry.twist.twist.angular.x = angular_velocity.x();
        odometry.twist.twist.angular.y = angular_velocity.y();
        odometry.twist.twist.angular.z = angular_velocity.z();
        for (int i = 0; i < 6; ++i)
        {
            odometry.pose.covariance[i * 6 + i] = pose_covariance_;
            odometry.twist.covariance[i * 6 + i] = twist_covariance_;
        }
        publisher_->publish(odometry);

        if (debug_motion_)
        {
            RCLCPP_INFO_THROTTLE(
                get_logger(), *get_clock(), 1000,
                "Visual odometry: base_v=[%.3f %.3f %.3f] m/s base_w=[%.3f %.3f %.3f] rad/s "
                "pose=[%.3f %.3f %.3f] inliers=%zu",
                velocity.x(), velocity.y(), velocity.z(),
                angular_velocity.x(), angular_velocity.y(), angular_velocity.z(),
                pose_.translation().x(), pose_.translation().y(), pose_.translation().z(),
                estimate.inlier_count);
        }
    }

    FeatureMsg::SharedPtr previous_;
    Eigen::Isometry3d base_from_camera_{Eigen::Isometry3d::Identity()};
    Eigen::Isometry3d pose_{Eigen::Isometry3d::Identity()};
    double pose_covariance_{1.0};
    double twist_covariance_{0.1};
    bool debug_motion_{false};
    rclcpp::Publisher<OdometryMsg>::SharedPtr publisher_;
    rclcpp::Publisher<IncrementMsg>::SharedPtr increment_publisher_;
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
    if (previous_count < 6 || current_count < 6 ||
        !std::isfinite(fx) || !std::isfinite(fy) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        fx <= 0.0 || fy <= 0.0)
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

    // EPnP is fast but its rotation is rough; refine on the inliers with
    // Levenberg-Marquardt so the rotation increment is usable by the ESKF.
    std::vector<cv::Point3f> inlier_object_points;
    std::vector<cv::Point2f> inlier_image_points;
    inlier_object_points.reserve(static_cast<std::size_t>(inliers.rows));
    inlier_image_points.reserve(static_cast<std::size_t>(inliers.rows));
    for (int row = 0; row < inliers.rows; ++row)
    {
        const int index = inliers.at<int>(row);
        inlier_object_points.push_back(object_points[static_cast<std::size_t>(index)]);
        inlier_image_points.push_back(image_points[static_cast<std::size_t>(index)]);
    }
    cv::solvePnPRefineLM(
        inlier_object_points, inlier_image_points, camera_matrix, cv::noArray(),
        rotation, translation);

    cv::Mat rotation_matrix;
    cv::Rodrigues(rotation, rotation_matrix);
    for (int row = 0; row < 3; ++row)
    {
        for (int column = 0; column < 3; ++column)
        {
            output.rotation[static_cast<std::size_t>(row * 3 + column)] =
                rotation_matrix.at<double>(row, column);
        }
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
