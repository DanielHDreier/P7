// Visual-inertial odometry with the 3D error-state Kalman filter in eskf.hpp.
//
// Prediction: every calibrated IMU sample on /imu/data_raw (accelerometer and
// gyroscope, Eq 7). Correction (Eq 8-9): each /visual_odom/increment message
// gives the base_link velocity and the rotation since the previous camera
// frame. While the robot is stationary, zero-velocity and zero-rate updates
// are applied instead, which also keeps the gyro bias estimate current.
//
// The output on /odometry/filtered and the odom -> base_link TF is planar
// (x, y, yaw) by default, because Nav2, SLAM Toolbox and the depth height
// filter all assume a level base_link.
//
// Approximation: measurements are applied when they arrive rather than at
// the camera timestamp. Feature extraction adds a roughly constant latency,
// so the rotation between consecutive arrivals matches the frame-to-frame
// rotation closely enough at the speeds this robot drives.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <deque>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "eskf.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "nav_msgs/msg/odometry.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/imu.hpp"
#include "tf2_ros/transform_broadcaster.h"
#include "woodland_navigation/msg/visual_odometry_increment.hpp"

namespace
{
using woodland::Eskf;
using IncrementMsg = woodland_navigation::msg::VisualOdometryIncrement;
using Vector3 = Eskf::Vector3;
using Matrix3 = Eskf::Matrix3;
using Quaternion = Eskf::Quaternion;

bool sameStamp(const builtin_interfaces::msg::Time &left,
               const builtin_interfaces::msg::Time &right)
{
    return left.sec == right.sec && left.nanosec == right.nanosec;
}

const char *resultName(Eskf::UpdateResult result)
{
    switch (result)
    {
    case Eskf::UpdateResult::Accepted:
        return "accepted";
    case Eskf::UpdateResult::Gated:
        return "gated";
    default:
        return "invalid";
    }
}

class EskfFusionNode final : public rclcpp::Node
{
public:
    EskfFusionNode()
        : Node("kalman_fusion_node")
    {
        woodland::EskfNoiseParameters noise;
        noise.accel_noise_density =
            declare_parameter<double>("accel_noise_density", noise.accel_noise_density);
        noise.gyro_noise_density =
            declare_parameter<double>("gyro_noise_density", noise.gyro_noise_density);
        noise.accel_bias_random_walk = declare_parameter<double>(
            "accel_bias_random_walk", noise.accel_bias_random_walk);
        noise.gyro_bias_random_walk = declare_parameter<double>(
            "gyro_bias_random_walk", noise.gyro_bias_random_walk);
        const double gravity = declare_parameter<double>("gravity", 9.80665);

        initial_sigma_.position =
            declare_parameter<double>("initial_position_sigma", initial_sigma_.position);
        initial_sigma_.velocity =
            declare_parameter<double>("initial_velocity_sigma", initial_sigma_.velocity);
        initial_sigma_.tilt =
            declare_parameter<double>("initial_tilt_sigma", initial_sigma_.tilt);
        initial_sigma_.yaw =
            declare_parameter<double>("initial_yaw_sigma", initial_sigma_.yaw);
        initial_sigma_.accel_bias =
            declare_parameter<double>("initial_accel_bias_sigma", initial_sigma_.accel_bias);
        initial_sigma_.gyro_bias =
            declare_parameter<double>("initial_gyro_bias_sigma", initial_sigma_.gyro_bias);

        visual_velocity_variance_ =
            declare_parameter<double>("visual_velocity_variance", 0.03);
        visual_rotation_variance_ =
            declare_parameter<double>("visual_rotation_variance", 2.5e-5);
        velocity_gate_ = declare_parameter<double>("velocity_gate", 11.34);
        rotation_gate_ = declare_parameter<double>("rotation_gate", 11.34);
        max_visual_speed_ = declare_parameter<double>("max_visual_speed", 0.75);
        velocity_median_window_ = static_cast<std::size_t>(
            declare_parameter<int>("velocity_median_window", 3));
        stationary_speed_threshold_ =
            declare_parameter<double>("stationary_speed_threshold", 0.05);
        stationary_gyro_threshold_ =
            declare_parameter<double>("stationary_gyro_threshold", 0.06);
        stationary_accel_threshold_ =
            declare_parameter<double>("stationary_accel_threshold", 0.2);
        zero_velocity_variance_ =
            declare_parameter<double>("zero_velocity_variance", 4e-4);
        zero_angular_rate_variance_ =
            declare_parameter<double>("zero_angular_rate_variance", 1e-4);
        init_duration_ = declare_parameter<double>("init_duration", 1.0);
        init_accel_std_threshold_ =
            declare_parameter<double>("init_accel_std_threshold", 0.15);
        visual_timeout_ = declare_parameter<double>("visual_timeout", 0.25);
        publish_tf_ = declare_parameter<bool>("publish_tf", true);
        publish_3d_ = declare_parameter<bool>("publish_3d", false);
        debug_motion_ = declare_parameter<bool>("debug_motion", false);

        const std::vector<double> positive = {
            noise.accel_noise_density, noise.gyro_noise_density,
            noise.accel_bias_random_walk, noise.gyro_bias_random_walk, gravity,
            initial_sigma_.position, initial_sigma_.velocity, initial_sigma_.tilt,
            initial_sigma_.yaw, initial_sigma_.accel_bias, initial_sigma_.gyro_bias,
            visual_velocity_variance_, visual_rotation_variance_, velocity_gate_,
            rotation_gate_, max_visual_speed_, stationary_speed_threshold_,
            stationary_gyro_threshold_, stationary_accel_threshold_,
            zero_velocity_variance_, zero_angular_rate_variance_, init_duration_,
            init_accel_std_threshold_, visual_timeout_};
        if (!std::all_of(positive.begin(), positive.end(),
                         [](double value) { return std::isfinite(value) && value > 0.0; }) ||
            velocity_median_window_ < 1)
        {
            throw std::invalid_argument(
                "ESKF noise, variances, gates, thresholds and durations must be positive "
                "and velocity_median_window must be at least 1");
        }

        filter_ = std::make_unique<Eskf>(noise, gravity);
        gravity_ = gravity;

        odometry_publisher_ =
            create_publisher<nav_msgs::msg::Odometry>("/odometry/filtered", 10);
        if (publish_tf_)
        {
            transform_broadcaster_ =
                std::make_shared<tf2_ros::TransformBroadcaster>(this);
        }
        imu_subscription_ = create_subscription<sensor_msgs::msg::Imu>(
            "/imu/data_raw",
            rclcpp::SensorDataQoS(),
            std::bind(&EskfFusionNode::imuCallback, this, std::placeholders::_1));
        increment_subscription_ = create_subscription<IncrementMsg>(
            "/visual_odom/increment",
            rclcpp::QoS(10).reliable(),
            std::bind(&EskfFusionNode::incrementCallback, this, std::placeholders::_1));
        timer_ = create_wall_timer(
            std::chrono::milliseconds(20),
            std::bind(&EskfFusionNode::publishEstimate, this));

        RCLCPP_INFO(get_logger(),
                    "Using 3D ESKF visual-inertial odometry; keep the robot still for "
                    "%.1f s to initialise",
                    init_duration_);
    }

private:
    void imuCallback(const sensor_msgs::msg::Imu::SharedPtr message)
    {
        const Vector3 accel(message->linear_acceleration.x,
                            message->linear_acceleration.y,
                            message->linear_acceleration.z);
        const Vector3 gyro(message->angular_velocity.x,
                           message->angular_velocity.y,
                           message->angular_velocity.z);
        if (!accel.allFinite() || !gyro.allFinite())
        {
            return;
        }
        const rclcpp::Time stamp(message->header.stamp, RCL_ROS_TIME);
        last_imu_receive_time_ = now();

        if (!filter_->initialized())
        {
            accumulateInitialization(stamp, accel, gyro);
            last_imu_stamp_ = stamp;
            return;
        }

        const double dt = (stamp - last_imu_stamp_).seconds();
        last_imu_stamp_ = stamp;
        if (!(dt > 0.0) || dt > 0.1)
        {
            RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000,
                                 "Skipping IMU sample with time step %.4f s", dt);
            return;
        }
        filter_->predict(accel, gyro, dt);

        last_gyro_ = gyro;
        gyro_sum_ += gyro;
        ++gyro_count_;
        const Vector3 world_acceleration =
            filter_->orientation() * (accel - filter_->accelBias()) +
            Vector3(0.0, 0.0, -gravity_);
        world_acceleration_sum_ += world_acceleration;
    }

    void accumulateInitialization(const rclcpp::Time &stamp, const Vector3 &accel,
                                  const Vector3 &gyro)
    {
        if (init_samples_ == 0)
        {
            init_start_ = stamp;
        }
        init_accel_sum_ += accel;
        init_accel_square_sum_ += accel.cwiseProduct(accel);
        init_gyro_sum_ += gyro;
        ++init_samples_;
        if ((stamp - init_start_).seconds() < init_duration_ || init_samples_ < 20)
        {
            return;
        }

        const double count = static_cast<double>(init_samples_);
        const Vector3 mean_accel = init_accel_sum_ / count;
        const Vector3 accel_variance =
            (init_accel_square_sum_ / count - mean_accel.cwiseProduct(mean_accel))
                .cwiseMax(0.0);
        const double accel_std = std::sqrt(accel_variance.maxCoeff());
        const Vector3 mean_gyro = init_gyro_sum_ / count;
        if (accel_std <= init_accel_std_threshold_ &&
            std::abs(mean_accel.norm() - gravity_) < 1.0)
        {
            filter_->initialize(mean_accel, mean_gyro, initial_sigma_);
            init_time_ = now();
            RCLCPP_INFO(get_logger(),
                        "ESKF initialised from %zu IMU samples: roll/pitch from gravity, "
                        "gyro bias [%.5f %.5f %.5f] rad/s",
                        init_samples_, mean_gyro.x(), mean_gyro.y(), mean_gyro.z());
        }
        else
        {
            RCLCPP_WARN_THROTTLE(
                get_logger(), *get_clock(), 2000,
                "Waiting to initialise the ESKF: keep the robot still "
                "(accelerometer std %.3f m/s^2, |a| %.2f m/s^2)",
                accel_std, mean_accel.norm());
        }
        init_samples_ = 0;
        init_accel_sum_.setZero();
        init_accel_square_sum_.setZero();
        init_gyro_sum_.setZero();
    }

    void incrementCallback(const IncrementMsg::SharedPtr message)
    {
        if (!filter_->initialized())
        {
            return;
        }
        last_visual_receive_time_ = now();
        const Vector3 measured_velocity(
            message->velocity[0], message->velocity[1], message->velocity[2]);
        const Quaternion measured_delta(
            message->delta_rotation[0], message->delta_rotation[1],
            message->delta_rotation[2], message->delta_rotation[3]);
        const bool continuous =
            have_increment_ && sameStamp(message->previous_stamp, last_increment_stamp_);
        last_increment_stamp_ = message->header.stamp;
        have_increment_ = true;

        if (!measured_velocity.allFinite() || !measured_delta.coeffs().allFinite() ||
            std::abs(measured_delta.norm() - 1.0) > 1e-3 ||
            measured_velocity.norm() > max_visual_speed_)
        {
            RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000,
                                 "Rejecting non-finite or implausible visual increment");
            filter_->cloneOrientation();
            resetFrameAccumulators();
            return;
        }

        velocity_window_.push_back(measured_velocity);
        while (velocity_window_.size() > velocity_median_window_)
        {
            velocity_window_.pop_front();
        }
        const Vector3 filtered_velocity = medianVelocity();

        const Vector3 mean_gyro =
            gyro_count_ > 0 ? Vector3(gyro_sum_ / static_cast<double>(gyro_count_))
                            : last_gyro_;
        const double rate = (mean_gyro - filter_->gyroBias()).norm();
        const Vector3 mean_world_acceleration =
            gyro_count_ > 0
                ? Vector3(world_acceleration_sum_ / static_cast<double>(gyro_count_))
                : Vector3::Zero();
        const bool stationary =
            velocity_window_.size() == velocity_median_window_ &&
            filtered_velocity.norm() <= stationary_speed_threshold_ &&
            measured_velocity.norm() <= stationary_speed_threshold_ &&
            rate <= stationary_gyro_threshold_ &&
            mean_world_acceleration.norm() <= stationary_accel_threshold_;
        stationary_samples_ = stationary ? stationary_samples_ + 1 : 0;
        const bool stationary_update =
            stationary_samples_ >= kStationaryConfirmationSamples;

        Eskf::UpdateResult velocity_result;
        if (stationary_update)
        {
            velocity_result = filter_->updateZeroVelocity(zero_velocity_variance_, 0.0);
            if (gyro_count_ > 0)
            {
                filter_->updateZeroAngularRate(
                    mean_gyro, zero_angular_rate_variance_, 0.0);
            }
        }
        else
        {
            velocity_result = filter_->updateBodyVelocity(
                filtered_velocity, visual_velocity_variance_, velocity_gate_);
        }

        if (velocity_result == Eskf::UpdateResult::Accepted)
        {
            consecutive_rejections_ = 0;
        }
        else if (++consecutive_rejections_ < kMaxConsecutiveRejections)
        {
            RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000,
                                 "Visual velocity %s by the ESKF",
                                 resultName(velocity_result));
        }
        else
        {
            // The filter has diverged from the camera; trust the camera again.
            filter_->resetVelocity(filtered_velocity, kForceAcceptVelocityVariance);
            RCLCPP_WARN(get_logger(),
                        "%zu visual velocities rejected in a row; resetting velocity to "
                        "[%.3f %.3f %.3f] m/s",
                        consecutive_rejections_, filtered_velocity.x(),
                        filtered_velocity.y(), filtered_velocity.z());
            consecutive_rejections_ = 0;
        }

        Eskf::UpdateResult rotation_result = Eskf::UpdateResult::Invalid;
        if (continuous && filter_->cloneValid())
        {
            rotation_result = filter_->updateRelativeRotation(
                measured_delta, visual_rotation_variance_, rotation_gate_);
            if (rotation_result == Eskf::UpdateResult::Gated)
            {
                RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000,
                                     "Visual rotation increment gated by the ESKF");
            }
        }
        filter_->cloneOrientation();
        resetFrameAccumulators();

        if (debug_motion_)
        {
            RCLCPP_INFO_THROTTLE(
                get_logger(), *get_clock(), 1000,
                "Fusion input: visual_v=[%.3f %.3f %.3f] m/s (%s) rotation %s%s "
                "gyro_bias=[%.5f %.5f %.5f] accel_bias=[%.3f %.3f %.3f]",
                filtered_velocity.x(), filtered_velocity.y(), filtered_velocity.z(),
                resultName(velocity_result), continuous ? resultName(rotation_result) : "skipped",
                stationary_update ? " [stationary]" : "",
                filter_->gyroBias().x(), filter_->gyroBias().y(), filter_->gyroBias().z(),
                filter_->accelBias().x(), filter_->accelBias().y(), filter_->accelBias().z());
        }
    }

    void resetFrameAccumulators()
    {
        gyro_sum_.setZero();
        gyro_count_ = 0;
        world_acceleration_sum_.setZero();
    }

    Vector3 medianVelocity() const
    {
        Vector3 result;
        for (int axis = 0; axis < 3; ++axis)
        {
            std::vector<double> values;
            values.reserve(velocity_window_.size());
            for (const Vector3 &velocity : velocity_window_)
            {
                values.push_back(velocity(axis));
            }
            const auto middle = values.begin() + values.size() / 2;
            std::nth_element(values.begin(), middle, values.end());
            result(axis) = *middle;
        }
        return result;
    }

    void publishEstimate()
    {
        if (!filter_->initialized())
        {
            return;
        }
        const rclcpp::Time current_time = now();
        if ((current_time - last_imu_receive_time_).seconds() > 0.2)
        {
            RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000,
                                 "No IMU data on /imu/data_raw for >0.2 s");
        }
        // Without camera updates the accelerometer-only velocity runs away, so
        // hold the velocity at zero (uncertain) until visual odometry returns.
        const rclcpp::Time last_visual =
            last_visual_receive_time_.nanoseconds() != 0 ? last_visual_receive_time_ : init_time_;
        if ((current_time - last_visual).seconds() > visual_timeout_)
        {
            filter_->resetVelocity(Vector3::Zero(), kStoppedVelocityVariance);
            filter_->invalidateClone();
            velocity_window_.clear();
            stationary_samples_ = 0;
        }

        const Matrix3 world_from_body = filter_->orientation().toRotationMatrix();
        const Vector3 &position = filter_->position();
        const double yaw = filter_->yaw();
        const Vector3 body_velocity = world_from_body.transpose() * filter_->velocity();
        const Vector3 body_rate = last_gyro_ - filter_->gyroBias();

        // World-frame marginals: dtheta is a body-frame (local) error.
        const auto &covariance = filter_->covariance();
        const Matrix3 position_covariance = covariance.block<3, 3>(Eskf::kP, Eskf::kP);
        const Matrix3 angle_covariance = world_from_body *
                                         covariance.block<3, 3>(Eskf::kTheta, Eskf::kTheta) *
                                         world_from_body.transpose();
        const Matrix3 position_angle_covariance =
            covariance.block<3, 3>(Eskf::kP, Eskf::kTheta) * world_from_body.transpose();
        const Matrix3 body_velocity_covariance =
            world_from_body.transpose() * covariance.block<3, 3>(Eskf::kV, Eskf::kV) *
            world_from_body;

        nav_msgs::msg::Odometry odometry;
        odometry.header.stamp = current_time;
        odometry.header.frame_id = "odom";
        odometry.child_frame_id = "base_link";
        odometry.pose.pose.position.x = position.x();
        odometry.pose.pose.position.y = position.y();
        Quaternion orientation(Eigen::AngleAxisd(yaw, Vector3::UnitZ()));
        if (publish_3d_)
        {
            odometry.pose.pose.position.z = position.z();
            orientation = filter_->orientation();
        }
        odometry.pose.pose.orientation.w = orientation.w();
        odometry.pose.pose.orientation.x = orientation.x();
        odometry.pose.pose.orientation.y = orientation.y();
        odometry.pose.pose.orientation.z = orientation.z();
        odometry.twist.twist.linear.x = body_velocity.x();
        odometry.twist.twist.linear.y = body_velocity.y();
        odometry.twist.twist.angular.z = body_rate.z();
        if (publish_3d_)
        {
            odometry.twist.twist.linear.z = body_velocity.z();
            odometry.twist.twist.angular.x = body_rate.x();
            odometry.twist.twist.angular.y = body_rate.y();
        }

        // Covariance index order: x, y, z, roll, pitch, yaw (6 x 6 row-major).
        for (int row = 0; row < 3; ++row)
        {
            for (int column = 0; column < 3; ++column)
            {
                odometry.pose.covariance[row * 6 + column] = position_covariance(row, column);
                odometry.pose.covariance[(row + 3) * 6 + column + 3] =
                    angle_covariance(row, column);
                odometry.pose.covariance[row * 6 + column + 3] =
                    position_angle_covariance(row, column);
                odometry.pose.covariance[(column + 3) * 6 + row] =
                    position_angle_covariance(row, column);
                odometry.twist.covariance[row * 6 + column] =
                    body_velocity_covariance(row, column);
            }
        }
        const double gyro_variance = 1e-4;
        for (int axis = 3; axis < 6; ++axis)
        {
            odometry.twist.covariance[axis * 6 + axis] = gyro_variance;
        }
        odometry_publisher_->publish(odometry);

        if (debug_motion_)
        {
            RCLCPP_INFO_THROTTLE(
                get_logger(), *get_clock(), 1000,
                "Fusion output (eskf): pose=[%.3f %.3f %.3f] z=%.3f velocity=[%.3f %.3f %.3f] "
                "yaw_rate=%.5f",
                position.x(), position.y(), yaw, position.z(), body_velocity.x(),
                body_velocity.y(), body_velocity.z(), body_rate.z());
        }

        if (transform_broadcaster_)
        {
            geometry_msgs::msg::TransformStamped transform;
            transform.header = odometry.header;
            transform.child_frame_id = odometry.child_frame_id;
            transform.transform.translation.x = odometry.pose.pose.position.x;
            transform.transform.translation.y = odometry.pose.pose.position.y;
            transform.transform.translation.z = odometry.pose.pose.position.z;
            transform.transform.rotation = odometry.pose.pose.orientation;
            transform_broadcaster_->sendTransform(transform);
        }
    }

    std::unique_ptr<Eskf> filter_;
    woodland::EskfInitialSigma initial_sigma_;
    double gravity_{9.80665};
    rclcpp::Publisher<nav_msgs::msg::Odometry>::SharedPtr odometry_publisher_;
    rclcpp::Subscription<sensor_msgs::msg::Imu>::SharedPtr imu_subscription_;
    rclcpp::Subscription<IncrementMsg>::SharedPtr increment_subscription_;
    rclcpp::TimerBase::SharedPtr timer_;
    std::shared_ptr<tf2_ros::TransformBroadcaster> transform_broadcaster_;

    // Initialisation from stationary IMU samples.
    rclcpp::Time init_start_{0, 0, RCL_ROS_TIME};
    rclcpp::Time init_time_{0, 0, RCL_ROS_TIME};
    std::size_t init_samples_{0};
    Vector3 init_accel_sum_{Vector3::Zero()};
    Vector3 init_accel_square_sum_{Vector3::Zero()};
    Vector3 init_gyro_sum_{Vector3::Zero()};

    // IMU bookkeeping between camera frames.
    rclcpp::Time last_imu_stamp_{0, 0, RCL_ROS_TIME};
    rclcpp::Time last_imu_receive_time_{0, 0, RCL_ROS_TIME};
    Vector3 last_gyro_{Vector3::Zero()};
    Vector3 gyro_sum_{Vector3::Zero()};
    std::size_t gyro_count_{0};
    Vector3 world_acceleration_sum_{Vector3::Zero()};

    // Visual bookkeeping.
    rclcpp::Time last_visual_receive_time_{0, 0, RCL_ROS_TIME};
    builtin_interfaces::msg::Time last_increment_stamp_;
    bool have_increment_{false};
    std::deque<Vector3> velocity_window_;
    std::size_t stationary_samples_{0};
    std::size_t consecutive_rejections_{0};

    double visual_velocity_variance_{0.03};
    double visual_rotation_variance_{2.5e-5};
    double velocity_gate_{11.34};
    double rotation_gate_{11.34};
    double max_visual_speed_{0.75};
    std::size_t velocity_median_window_{3};
    double stationary_speed_threshold_{0.05};
    double stationary_gyro_threshold_{0.06};
    double stationary_accel_threshold_{0.2};
    double zero_velocity_variance_{4e-4};
    double zero_angular_rate_variance_{1e-4};
    double init_duration_{1.0};
    double init_accel_std_threshold_{0.15};
    double visual_timeout_{0.25};
    bool publish_tf_{true};
    bool publish_3d_{false};
    bool debug_motion_{false};

    static constexpr std::size_t kStationaryConfirmationSamples = 3;
    static constexpr std::size_t kMaxConsecutiveRejections = 5;
    static constexpr double kForceAcceptVelocityVariance = 0.05;
    static constexpr double kStoppedVelocityVariance = 0.25;  // (0.5 m/s)^2
};
}  // namespace

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    int exit_code = 0;
    try
    {
        rclcpp::spin(std::make_shared<EskfFusionNode>());
    }
    catch (const std::exception &exception)
    {
        RCLCPP_FATAL(rclcpp::get_logger("kalman_fusion_node"), "%s", exception.what());
        exit_code = 1;
    }
    rclcpp::shutdown();
    return exit_code;
}
