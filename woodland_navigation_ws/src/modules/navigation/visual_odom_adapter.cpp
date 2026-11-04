#include <cmath>
#include <functional>
#include <memory>

#include "nav_msgs/msg/odometry.hpp"
#include "rclcpp/rclcpp.hpp"
#include "woodland_navigation/msg/motion_estimate.hpp"

class VisualOdomAdapter final : public rclcpp::Node
{
public:
    VisualOdomAdapter()
        : Node("visual_odom_adapter")
    {
        forward_sign_ = declare_parameter<double>("forward_sign", -1.0);
        lateral_sign_ = declare_parameter<double>("lateral_sign", 1.0);
        pose_covariance_ = declare_parameter<double>("pose_covariance", 1.0);
        twist_covariance_ = declare_parameter<double>("twist_covariance", 0.1);

        odom_pub_ = create_publisher<nav_msgs::msg::Odometry>(
            "visual_odom", rclcpp::QoS(10).reliable());
        estimate_sub_ = create_subscription<woodland_navigation::msg::MotionEstimate>(
            "motion_estimate",
            rclcpp::QoS(10).reliable(),
            std::bind(&VisualOdomAdapter::estimate_callback, this, std::placeholders::_1));
    }

private:
    void estimate_callback(
        const woodland_navigation::msg::MotionEstimate::SharedPtr message)
    {
        if (!message->valid || !std::isfinite(message->vx) ||
            !std::isfinite(message->vy) || !std::isfinite(message->vz)) {
            return;
        }

        const double current_time =
            static_cast<double>(message->header.stamp.sec) +
            static_cast<double>(message->header.stamp.nanosec) * 1e-9;
        if (last_time_ > 0.0 && current_time > last_time_) {
            const double dt = current_time - last_time_;
            x_ += forward_sign_ * message->vz * dt;
            y_ += lateral_sign_ * message->vx * dt;
        }
        last_time_ = current_time;

        nav_msgs::msg::Odometry odometry;
        odometry.header.stamp = message->header.stamp;
        odometry.header.frame_id = "odom";
        odometry.child_frame_id = "base_link";

        odometry.pose.pose.position.x = x_;
        odometry.pose.pose.position.y = y_;
        odometry.pose.pose.orientation.w = 1.0;
        odometry.twist.twist.linear.x = forward_sign_ * message->vz;
        odometry.twist.twist.linear.y = lateral_sign_ * message->vx;

        for (int i = 0; i < 6; ++i) {
            odometry.pose.covariance[i * 6 + i] = pose_covariance_;
            odometry.twist.covariance[i * 6 + i] = twist_covariance_;
        }
        odometry.pose.covariance[35] = 100.0;
        odometry.twist.covariance[35] = 100.0;
        odom_pub_->publish(odometry);
    }

    double forward_sign_;
    double lateral_sign_;
    double pose_covariance_;
    double twist_covariance_;
    double last_time_{0.0};
    double x_{0.0};
    double y_{0.0};
    rclcpp::Publisher<nav_msgs::msg::Odometry>::SharedPtr odom_pub_;
    rclcpp::Subscription<woodland_navigation::msg::MotionEstimate>::SharedPtr estimate_sub_;
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<VisualOdomAdapter>());
    rclcpp::shutdown();
    return 0;
}
