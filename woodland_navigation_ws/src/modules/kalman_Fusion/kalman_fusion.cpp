#include <Eigen/Cholesky>
#include <Eigen/Core>
#include <Eigen/Geometry>
#include <Eigen/LU>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <deque>
#include <functional>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

#include "geometry_msgs/msg/transform_stamped.hpp"
#include "nav_msgs/msg/odometry.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/imu.hpp"
#include "tf2_ros/transform_broadcaster.h"

namespace
{
using Matrix6d = Eigen::Matrix<double, 6, 6>;
using Matrix26d = Eigen::Matrix<double, 2, 6>;
using Matrix2d = Eigen::Matrix2d;
using Vector2d = Eigen::Vector2d;
using Vector3d = Eigen::Vector3d;
using Vector6d = Eigen::Matrix<double, 6, 1>;

enum class FilterType
{
    Ekf,
    Eskf,
    InvariantEkf
};

Matrix2d rotation(double angle)
{
    const double cosine = std::cos(angle);
    const double sine = std::sin(angle);
    Matrix2d result;
    result << cosine, -sine, sine, cosine;
    return result;
}

constexpr double kPi = 3.14159265358979323846;

Matrix2d rotationIntegral(double angle)
{
    if (std::abs(angle) < 1e-6)
    {
        Matrix2d result;
        result << 1.0, -angle / 2.0, angle / 2.0, 1.0;
        return result;
    }

    const double a = std::sin(angle) / angle;
    const double b = (1.0 - std::cos(angle)) / angle;
    Matrix2d result;
    result << a, -b, b, a;
    return result;
}

class PlanarOdometryFilter
{
public:
    PlanarOdometryFilter(FilterType type, double gate)
        : type_(type), gate_(gate)
    {
        covariance_.setZero();
        if (type_ == FilterType::InvariantEkf)
        {
            covariance_.diagonal() << 1e-4, 0.5, 0.5, 0.25, 0.25, 1e-6;
        }
        else
        {
            covariance_.diagonal() << 0.25, 0.25, 1e-4, 0.5, 0.5, 1e-6;
        }
    }

    void setGyroBias(double bias)
    {
        gyro_bias_ = bias;
    }

    void setVelocityProcessNoise(double noise)
    {
        velocity_process_noise_ = noise;
    }

    // body_acceleration: gravity-compensated planar IMU acceleration in base_link.
    void predict(double dt, double measured_yaw_rate,
                 const Vector2d &body_acceleration = Vector2d::Zero())
    {
        if (!(dt > 0.0) || !std::isfinite(dt))
        {
            return;
        }

        const double yaw_rate = measured_yaw_rate;
        const double delta_yaw = yaw_rate * dt;
        const Matrix2d old_rotation = rotation(yaw_);
        position_ += velocity_ * dt;
        const Vector2d old_velocity = velocity_;
        const Vector2d world_acceleration = old_rotation * body_acceleration;
        velocity_ = rotation(delta_yaw) * old_velocity + world_acceleration * dt;
        yaw_ = std::remainder(yaw_ + delta_yaw, 2.0 * kPi);

        Matrix6d transition = Matrix6d::Identity();
        if (type_ == FilterType::InvariantEkf)
        {
            const Matrix2d frame_rotation = rotation(-delta_yaw);
            transition.block<2, 2>(1, 1) = frame_rotation;
            transition.block<2, 2>(3, 3) = frame_rotation;
            transition.block<2, 2>(3, 1) = Matrix2d::Identity() * dt;
            const Vector2d body_velocity = old_rotation.transpose() * velocity_;
            transition.block<2, 1>(1, 5) =
                Vector2d(-body_velocity.y(), body_velocity.x()) * dt;
            transition(0, 5) = -dt;
            // Body-frame acceleration couples heading error into velocity error.
            transition.block<2, 1>(1, 0) =
                Vector2d(-body_acceleration.y(), body_acceleration.x()) * dt;
        }
        else
        {
            transition(0, 3) = dt;
            transition(1, 4) = dt;
            transition(2, 5) = -dt;
            transition.block<2, 2>(3, 3) = rotation(delta_yaw);
            transition.block<2, 1>(3, 5) =
                rotation(delta_yaw) * Vector2d(old_velocity.y(), -old_velocity.x()) * dt;
            // d(R(yaw) a dt)/d(yaw)
            transition.block<2, 1>(3, 2) =
                Vector2d(-world_acceleration.y(), world_acceleration.x()) * dt;
        }

        Matrix6d process_noise = Matrix6d::Zero();
        if (type_ == FilterType::InvariantEkf)
        {
            process_noise.diagonal() << 1e-3, velocity_process_noise_,
                velocity_process_noise_, 1e-4, 1e-4, 1e-5;
        }
        else
        {
            process_noise.diagonal() << 1e-4, 1e-4, 1e-3, velocity_process_noise_,
                velocity_process_noise_, 1e-5;
        }
        covariance_ =
            transition * covariance_ * transition.transpose() + process_noise * dt;
        covariance_ = 0.5 * (covariance_ + covariance_.transpose());
    }

    bool updateBodyVelocity(const Vector2d &measurement, double measurement_variance)
    {
        if (!measurement.allFinite() || !(measurement_variance > 0.0))
        {
            return false;
        }

        const Matrix2d body_from_world = rotation(yaw_).transpose();
        const Vector2d predicted = body_from_world * velocity_;
        const Vector2d innovation = measurement - predicted;
        Matrix26d observation = Matrix26d::Zero();
        if (type_ == FilterType::InvariantEkf)
        {
            observation(0, 0) = predicted.y();
            observation(1, 0) = -predicted.x();
            observation.block<2, 2>(0, 1).setIdentity();
        }
        else
        {
            observation(0, 2) = predicted.y();
            observation(1, 2) = -predicted.x();
            observation.block<2, 2>(0, 3) = body_from_world;
        }

        const Matrix2d measurement_noise =
            Matrix2d::Identity() * measurement_variance;
        const Matrix2d innovation_covariance =
            observation * covariance_ * observation.transpose() + measurement_noise;
        const Eigen::LDLT<Matrix2d> solver(innovation_covariance);
        if (solver.info() != Eigen::Success || !solver.isPositive())
        {
            return false;
        }
        const double mahalanobis =
            innovation.dot(solver.solve(innovation));
        if (!std::isfinite(mahalanobis) || mahalanobis > gate_)
        {
            return false;
        }

        const Eigen::Matrix<double, 6, 2> gain =
            covariance_ * observation.transpose() *
            solver.solve(Matrix2d::Identity());
        const Vector6d correction = gain * innovation;
        const Matrix6d identity = Matrix6d::Identity();
        const Matrix6d residual_map = identity - gain * observation;
        covariance_ =
            residual_map * covariance_ * residual_map.transpose() +
            gain * measurement_noise * gain.transpose();

        applyCorrection(correction);
        covariance_ = 0.5 * (covariance_ + covariance_.transpose());
        return true;
    }

    // Set the world-frame velocity from a body-frame value and make the filter
    // uncertain about it, so the next real measurement is not gated out
    // against a falsely confident value.
    void resetVelocity(const Vector2d &body_velocity, double variance)
    {
        velocity_ = rotation(yaw_) * body_velocity;
        const int first = type_ == FilterType::InvariantEkf ? 1 : 3;
        covariance_.block<2, 6>(first, 0).setZero();
        covariance_.block<6, 2>(0, first).setZero();
        covariance_.block<2, 2>(first, first) = Matrix2d::Identity() * variance;
    }

    void stopMotion()
    {
        resetVelocity(Vector2d::Zero(), kStoppedVelocityVariance);
    }

    const Vector2d &position() const
    {
        return position_;
    }

    const Vector2d &velocity() const
    {
        return velocity_;
    }

    double yaw() const
    {
        return yaw_;
    }

    double gyroBias() const
    {
        return gyro_bias_;
    }

    Matrix6d worldCovariance() const
    {
        if (type_ != FilterType::InvariantEkf)
        {
            return covariance_;
        }

        Matrix6d conversion = Matrix6d::Zero();
        const Matrix2d world_from_body = rotation(yaw_);
        conversion.block<2, 2>(0, 3) = world_from_body;
        conversion(2, 0) = 1.0;
        conversion.block<2, 2>(3, 1) = world_from_body;
        conversion(5, 5) = 1.0;
        return conversion * covariance_ * conversion.transpose();
    }

private:
    void applyCorrection(const Vector6d &correction)
    {
        if (type_ == FilterType::InvariantEkf)
        {
            const Matrix2d world_from_body = rotation(yaw_);
            const double delta_yaw = correction(0);
            const Matrix2d exp_translation = rotationIntegral(delta_yaw);
            const Vector2d delta_velocity =
                correction.segment<2>(1);
            const Vector2d delta_position =
                correction.segment<2>(3);
            velocity_ += world_from_body * exp_translation * delta_velocity;
            position_ += world_from_body * exp_translation * delta_position;
            yaw_ = std::remainder(yaw_ + delta_yaw, 2.0 * kPi);
            gyro_bias_ += correction(5);
            return;
        }

        position_ += correction.segment<2>(0);
        yaw_ = std::remainder(yaw_ + correction(2), 2.0 * kPi);
        velocity_ += correction.segment<2>(3);
        gyro_bias_ += correction(5);

        if (type_ == FilterType::Eskf)
        {
            Matrix6d reset = Matrix6d::Identity();
            reset(2, 2) = 1.0 - 0.5 * correction(2);
            covariance_ = reset * covariance_ * reset.transpose();
        }
    }

    FilterType type_;
    double gate_;
    Vector2d position_{Vector2d::Zero()};
    Vector2d velocity_{Vector2d::Zero()};
    double yaw_{0.0};
    double gyro_bias_{0.0};
    double velocity_process_noise_{0.08};
    Matrix6d covariance_;
    static constexpr double kStoppedVelocityVariance = 0.25;  // (0.5 m/s)^2
};

class KalmanFusionNode final : public rclcpp::Node
{
public:
    KalmanFusionNode()
        : Node("kalman_fusion_node")
    {
        const std::string filter_name =
            declare_parameter<std::string>("filter_type", "ekf");
        filter_name_ = filter_name;
        const double velocity_variance =
            declare_parameter<double>("visual_velocity_variance", 0.03);
        const double innovation_gate =
            declare_parameter<double>("innovation_gate", 9.21);
        const double max_visual_speed =
            declare_parameter<double>("max_visual_speed", 0.75);
        const double gyro_bias =
            declare_parameter<double>("gyro_bias_z", 0.0);
        const double stationary_speed_threshold =
            declare_parameter<double>("stationary_speed_threshold", 0.05);
        const double stationary_gyro_threshold =
            declare_parameter<double>("stationary_gyro_threshold", 0.06);
        auto_calibrate_gyro_bias_ =
            declare_parameter<bool>("auto_calibrate_gyro_bias", false);
        publish_tf_ = declare_parameter<bool>("publish_tf", true);
        use_imu_acceleration_ =
            declare_parameter<bool>("use_imu_acceleration", true);
        gravity_time_constant_ =
            declare_parameter<double>("gravity_time_constant", 30.0);
        stationary_accel_threshold_ =
            declare_parameter<double>("stationary_accel_threshold", 0.2);
        max_linear_acceleration_ =
            declare_parameter<double>("max_linear_acceleration", 4.0);
        const double accel_velocity_noise =
            declare_parameter<double>("accel_velocity_process_noise", 0.02);
        debug_motion_ = declare_parameter<bool>("debug_motion", false);

        FilterType filter_type;
        if (filter_name == "ekf")
        {
            filter_type = FilterType::Ekf;
        }
        else if (filter_name == "planar_eskf")
        {
            // The 3D 15-state ESKF is the separate eskf_fusion_node
            // (filter_type:=eskf in sensors.launch.py).
            filter_type = FilterType::Eskf;
        }
        else if (filter_name == "inekf" || filter_name == "ikf")
        {
            filter_type = FilterType::InvariantEkf;
        }
        else
        {
            throw std::invalid_argument(
                "filter_type must be one of: ekf, planar_eskf, inekf");
        }
        if (!(velocity_variance > 0.0) || !(innovation_gate > 0.0) ||
            !(max_visual_speed > 0.0) ||
            !(stationary_speed_threshold > 0.0) ||
            !(stationary_gyro_threshold > 0.0) ||
            !std::isfinite(gyro_bias) || !std::isfinite(velocity_variance) ||
            !std::isfinite(innovation_gate) || !std::isfinite(max_visual_speed) ||
            !std::isfinite(stationary_speed_threshold) ||
            !std::isfinite(stationary_gyro_threshold) ||
            !(gravity_time_constant_ > 0.0) || !(stationary_accel_threshold_ > 0.0) || !(max_linear_acceleration_ > 0.0) ||
            !(accel_velocity_noise > 0.0))
        {
            throw std::invalid_argument(
                "filter variances, innovation gate, and maximum speed must be positive");
        }

        filter_ = std::make_unique<PlanarOdometryFilter>(
            filter_type, innovation_gate);
        filter_->setGyroBias(gyro_bias);
        if (use_imu_acceleration_)
        {
            // The accelerometer now drives velocity, so the random-walk noise can be lower.
            filter_->setVelocityProcessNoise(accel_velocity_noise);
        }
        gyro_bias_calibrated_ = !auto_calibrate_gyro_bias_;
        max_visual_speed_ = max_visual_speed;
        visual_velocity_variance_ = velocity_variance;
        stationary_speed_threshold_ = stationary_speed_threshold;
        stationary_gyro_threshold_ = stationary_gyro_threshold;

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
            std::bind(&KalmanFusionNode::imuCallback, this, std::placeholders::_1));
        visual_subscription_ = create_subscription<nav_msgs::msg::Odometry>(
            "/visual_odom",
            rclcpp::QoS(10).reliable(),
            std::bind(&KalmanFusionNode::visualCallback, this, std::placeholders::_1));
        timer_ = create_wall_timer(
            std::chrono::milliseconds(20),
            std::bind(&KalmanFusionNode::publishEstimate, this));

        RCLCPP_INFO(get_logger(), "Using %s for planar visual-inertial odometry (%s)",
                    filter_name.c_str(),
                    use_imu_acceleration_ ? "gyro + accelerometer" : "gyro yaw rate only");
    }

private:
    void imuCallback(const sensor_msgs::msg::Imu::SharedPtr message)
    {
        const Vector3d gyro(message->angular_velocity.x,
                            message->angular_velocity.y,
                            message->angular_velocity.z);
        const Vector3d accel(message->linear_acceleration.x,
                             message->linear_acceleration.y,
                             message->linear_acceleration.z);
        if (!gyro.allFinite())
        {
            return;
        }

        const rclcpp::Time current_time = now();
        const double imu_dt = last_imu_time_.nanoseconds() == 0
                                  ? 0.0
                                  : (current_time - last_imu_time_).seconds();
        yaw_rate_ = gyro.z();
        last_imu_time_ = current_time;
        gyro_window_.push_back(yaw_rate_);
        if (gyro_window_.size() > kGyroWindowSize)
        {
            gyro_window_.pop_front();
        }

        if (use_imu_acceleration_ && accel.allFinite())
        {
            updateGravity(gyro, accel, imu_dt);
        }

        // Integrate at IMU rate so the accelerometer input is not undersampled.
        if (initialized_)
        {
            const double dt = (current_time - last_update_time_).seconds();
            if (dt > 0.0)
            {
                filter_->predict(std::min(dt, 0.1), currentYawRate(current_time),
                                 currentLinearAcceleration(current_time));
                last_update_time_ = current_time;
            }
        }
    }

    // Track gravity in the IMU frame: rotate it with all three gyro axes and pull
    // it toward the accelerometer, quickly while stationary and only very slowly
    // while moving (so real acceleration is not absorbed). What remains after
    // subtracting it is the robot's linear acceleration; this also removes the
    // mounting tilt and slowly varying accelerometer bias.
    void updateGravity(const Vector3d &gyro, const Vector3d &accel, double dt)
    {
        if (!gravity_initialized_)
        {
            gravity_body_ = accel;
            gravity_initialized_ = true;
            linear_acceleration_.setZero();
            return;
        }
        if (!(dt > 0.0) || dt > 0.1)
        {
            return;
        }

        Vector3d angular_rate = gyro;
        angular_rate.z() -= filter_->gyroBias();
        gravity_body_ -= angular_rate.cross(gravity_body_) * dt;

        // Fast-track only while confirmed stationary AND this sample shows no
        // acceleration, so the start of a motion is not absorbed into gravity.
        const bool imu_quiet =
            (accel - gravity_body_).head<2>().norm() <= stationary_accel_threshold_;
        const double time_constant =
            stationary_samples_ >= kStationaryConfirmationSamples && imu_quiet
                ? kStationaryGravityTimeConstant
                : gravity_time_constant_;
        gravity_body_ += (accel - gravity_body_) * (dt / (time_constant + dt));

        const Vector3d linear = accel - gravity_body_;
        linear_acceleration_ = linear.head<2>();
        const double norm = linear_acceleration_.norm();
        if (norm > max_linear_acceleration_)
        {
            linear_acceleration_ *= max_linear_acceleration_ / norm;
        }
    }

    Vector2d currentLinearAcceleration(const rclcpp::Time &current_time) const
    {
        if (!use_imu_acceleration_ || !gravity_initialized_ ||
            last_imu_time_.nanoseconds() == 0 ||
            (current_time - last_imu_time_).seconds() > 0.2)
        {
            return Vector2d::Zero();
        }
        return linear_acceleration_;
    }

    void visualCallback(const nav_msgs::msg::Odometry::SharedPtr message)
    {
        const Vector2d measured_velocity(
            message->twist.twist.linear.x,
            message->twist.twist.linear.y);
        if (!measured_velocity.allFinite() ||
            measured_velocity.norm() > max_visual_speed_)
        {
            RCLCPP_WARN_THROTTLE(
                get_logger(), *get_clock(), 2000,
                "Rejecting non-finite or implausible visual velocity");
            return;
        }

        last_visual_receive_time_ = now();
        velocity_window_.push_back(measured_velocity);
        if (velocity_window_.size() > kVelocityWindowSize)
        {
            velocity_window_.pop_front();
        }
        const Vector2d filtered_velocity = medianVelocity();

        if (!initialized_)
        {
            initialized_ = true;
            last_update_time_ = now();
        }
        else
        {
            const rclcpp::Time current_time = now();
            const double dt = (current_time - last_update_time_).seconds();
            if (dt > 0.0)
            {
                filter_->predict(std::min(dt, 0.1), currentYawRate(current_time),
                                 currentLinearAcceleration(current_time));
                last_update_time_ = current_time;
            }
        }

        const double yaw_rate = currentYawRate(now());
        if (debug_motion_)
        {
            RCLCPP_INFO_THROTTLE(
                get_logger(), *get_clock(), 1000,
                "Fusion input: visual_v=[%.3f %.3f] m/s imu_yaw_rate=%.5f rad/s bias=%.5f "
                "imu_lin_acc=[%.3f %.3f] m/s^2 gravity=[%.2f %.2f %.2f]",
                filtered_velocity.x(), filtered_velocity.y(), yaw_rate_,
                filter_->gyroBias(), linear_acceleration_.x(), linear_acceleration_.y(),
                gravity_body_.x(), gravity_body_.y(), gravity_body_.z());
        }
        // The accelerometer reacts to the robot starting to move long before the
        // median-filtered visual velocity does.
        const bool imu_quiet =
            !use_imu_acceleration_ ||
            linear_acceleration_.norm() <= stationary_accel_threshold_;
        const bool stationary =
            velocity_window_.size() == kVelocityWindowSize &&
            filtered_velocity.norm() <= stationary_speed_threshold_ &&
            // The median lags ~5 frames when pulling away; the raw sample does not.
            measured_velocity.norm() <= stationary_speed_threshold_ &&
            std::abs(yaw_rate) <= stationary_gyro_threshold_ && imu_quiet;
        stationary_samples_ = stationary ? stationary_samples_ + 1 : 0;
        const bool stationary_update = stationary_samples_ >= kStationaryConfirmationSamples;
        if (stationary_update && !gyro_bias_calibrated_ &&
            gyro_window_.size() >= kMinimumGyroSamples)
        {
            const double estimated_bias =
                std::accumulate(gyro_window_.begin(), gyro_window_.end(), 0.0) /
                static_cast<double>(gyro_window_.size());
            filter_->setGyroBias(estimated_bias);
            gyro_bias_calibrated_ = true;
            RCLCPP_INFO(get_logger(), "Calibrated stationary yaw gyro bias to %.5f rad/s",
                        estimated_bias);
        }
        Vector2d velocity_measurement = filtered_velocity;
        if (stationary_update)
        {
            velocity_measurement.setZero();
        }
        const double measurement_variance =
            stationary_update ? kZeroVelocityVariance : visual_velocity_variance_;
        if (!filter_->updateBodyVelocity(
                velocity_measurement, measurement_variance))
        {
            ++consecutive_rejections_;
            if (consecutive_rejections_ < kMaxConsecutiveRejections)
            {
                RCLCPP_WARN_THROTTLE(
                    get_logger(), *get_clock(), 2000,
                    "Rejecting visual velocity outside the filter innovation gate");
                return;
            }
            // The filter has diverged from the camera; trust the camera again.
            filter_->resetVelocity(velocity_measurement, kForceAcceptVelocityVariance);
            RCLCPP_WARN(
                get_logger(),
                "%zu visual velocities rejected in a row; resetting velocity to [%.3f %.3f] m/s",
                consecutive_rejections_, velocity_measurement.x(), velocity_measurement.y());
        }
        consecutive_rejections_ = 0;
        last_visual_time_ = now();
    }

    Vector2d medianVelocity() const
    {
        std::vector<double> x;
        std::vector<double> y;
        x.reserve(velocity_window_.size());
        y.reserve(velocity_window_.size());
        for (const Vector2d &velocity : velocity_window_)
        {
            x.push_back(velocity.x());
            y.push_back(velocity.y());
        }
        const auto middle = x.begin() + x.size() / 2;
        std::nth_element(x.begin(), middle, x.end());
        const auto y_middle = y.begin() + y.size() / 2;
        std::nth_element(y.begin(), y_middle, y.end());
        return Vector2d(*middle, *y_middle);
    }

    double currentYawRate(const rclcpp::Time &current_time) const
    {
        if (last_imu_time_.nanoseconds() == 0 ||
            (current_time - last_imu_time_).seconds() > 0.2)
        {
            return 0.0;
        }
        return yaw_rate_ - filter_->gyroBias();
    }

    void publishEstimate()
    {
        if (!initialized_)
        {
            return;
        }

        const rclcpp::Time current_time = now();
        const double dt = (current_time - last_update_time_).seconds();
        if (dt > 0.0)
        {
            filter_->predict(std::min(dt, 0.1), currentYawRate(current_time),
                             currentLinearAcceleration(current_time));
            last_update_time_ = current_time;
        }
        if (last_imu_time_.nanoseconds() == 0 ||
            (current_time - last_imu_time_).seconds() > 0.2)
        {
            RCLCPP_WARN_THROTTLE(
                get_logger(), *get_clock(), 2000,
                "No IMU data on /imu/data_raw for >0.2 s; predicting without gyro/accelerometer");
        }
        // Only zero the velocity when no visual messages arrive at all; gate
        // rejections are handled by the force-accept in visualCallback.
        if (last_visual_receive_time_.nanoseconds() != 0 &&
            (current_time - last_visual_receive_time_).seconds() > 0.25)
        {
            filter_->stopMotion();
        }

        nav_msgs::msg::Odometry odometry;
        odometry.header.stamp = current_time;
        odometry.header.frame_id = "odom";
        odometry.child_frame_id = "base_link";
        odometry.pose.pose.position.x = filter_->position().x();
        odometry.pose.pose.position.y = filter_->position().y();
        odometry.pose.pose.orientation.z = std::sin(filter_->yaw() / 2.0);
        odometry.pose.pose.orientation.w = std::cos(filter_->yaw() / 2.0);

        const Matrix2d body_from_world = rotation(filter_->yaw()).transpose();
        const Vector2d body_velocity = body_from_world * filter_->velocity();
        odometry.twist.twist.linear.x = body_velocity.x();
        odometry.twist.twist.linear.y = body_velocity.y();
        odometry.twist.twist.angular.z = currentYawRate(current_time);

        const Matrix6d covariance = filter_->worldCovariance();
        odometry.pose.covariance[0] = covariance(0, 0);
        odometry.pose.covariance[1] = covariance(0, 1);
        odometry.pose.covariance[5] = covariance(0, 2);
        odometry.pose.covariance[6] = covariance(1, 0);
        odometry.pose.covariance[7] = covariance(1, 1);
        odometry.pose.covariance[11] = covariance(1, 2);
        odometry.pose.covariance[30] = covariance(2, 0);
        odometry.pose.covariance[31] = covariance(2, 1);
        odometry.pose.covariance[35] = covariance(2, 2);
        odometry.pose.covariance[14] = 1e6;
        odometry.pose.covariance[21] = 1e6;
        odometry.pose.covariance[28] = 1e6;

        const Matrix2d body_covariance =
            body_from_world * covariance.block<2, 2>(3, 3) *
            body_from_world.transpose();
        odometry.twist.covariance[0] = body_covariance(0, 0);
        odometry.twist.covariance[1] = body_covariance(0, 1);
        odometry.twist.covariance[6] = body_covariance(1, 0);
        odometry.twist.covariance[7] = body_covariance(1, 1);
        odometry.twist.covariance[35] = 0.01;
        odometry.twist.covariance[14] = 1e6;
        odometry.twist.covariance[21] = 1e6;
        odometry.twist.covariance[28] = 1e6;
        odometry_publisher_->publish(odometry);
        if (debug_motion_)
        {
            RCLCPP_INFO_THROTTLE(
                get_logger(), *get_clock(), 1000,
                "Fusion output (%s): pose=[%.3f %.3f %.3f] velocity=[%.3f %.3f] yaw_rate=%.5f",
                filter_name_.c_str(), odometry.pose.pose.position.x,
                odometry.pose.pose.position.y, filter_->yaw(),
                odometry.twist.twist.linear.x, odometry.twist.twist.linear.y,
                odometry.twist.twist.angular.z);
        }

        if (transform_broadcaster_)
        {
            geometry_msgs::msg::TransformStamped transform;
            transform.header = odometry.header;
            transform.child_frame_id = odometry.child_frame_id;
            transform.transform.translation.x = filter_->position().x();
            transform.transform.translation.y = filter_->position().y();
            transform.transform.rotation = odometry.pose.pose.orientation;
            transform_broadcaster_->sendTransform(transform);
        }
    }

    std::unique_ptr<PlanarOdometryFilter> filter_;
    rclcpp::Publisher<nav_msgs::msg::Odometry>::SharedPtr odometry_publisher_;
    rclcpp::Subscription<sensor_msgs::msg::Imu>::SharedPtr imu_subscription_;
    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr visual_subscription_;
    rclcpp::TimerBase::SharedPtr timer_;
    std::shared_ptr<tf2_ros::TransformBroadcaster> transform_broadcaster_;
    rclcpp::Time last_update_time_{0, 0, RCL_ROS_TIME};
    rclcpp::Time last_imu_time_{0, 0, RCL_ROS_TIME};
    rclcpp::Time last_visual_time_{0, 0, RCL_ROS_TIME};
    rclcpp::Time last_visual_receive_time_{0, 0, RCL_ROS_TIME};
    std::size_t consecutive_rejections_{0};
    double yaw_rate_{0.0};
    Vector3d gravity_body_{0.0, 0.0, 9.80665};
    Vector2d linear_acceleration_{Vector2d::Zero()};
    bool gravity_initialized_{false};
    bool use_imu_acceleration_{true};
    double gravity_time_constant_{30.0};
    double stationary_accel_threshold_{0.2};
    double max_linear_acceleration_{4.0};
    double max_visual_speed_{0.75};
    bool initialized_{false};
    bool publish_tf_{true};
    std::deque<Vector2d> velocity_window_;
    std::deque<double> gyro_window_;
    std::size_t stationary_samples_{0};
    double visual_velocity_variance_{0.03};
    double stationary_speed_threshold_{0.05};
    double stationary_gyro_threshold_{0.06};
    bool auto_calibrate_gyro_bias_{true};
    bool debug_motion_{false};
    std::string filter_name_{"ekf"};
    bool gyro_bias_calibrated_{false};
    static constexpr std::size_t kVelocityWindowSize = 9;
    static constexpr std::size_t kGyroWindowSize = 200;
    static constexpr std::size_t kMinimumGyroSamples = 20;
    static constexpr std::size_t kStationaryConfirmationSamples = 3;
    static constexpr std::size_t kMaxConsecutiveRejections = 5;
    static constexpr double kForceAcceptVelocityVariance = 0.05;
    static constexpr double kZeroVelocityVariance = 0.0004;
    static constexpr double kStationaryGravityTimeConstant = 0.2;
};
}

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    int exit_code = 0;
    try
    {
        rclcpp::spin(std::make_shared<KalmanFusionNode>());
    }
    catch (const std::exception &exception)
    {
        RCLCPP_FATAL(rclcpp::get_logger("kalman_fusion_node"), "%s",
                     exception.what());
        exit_code = 1;
    }
    rclcpp::shutdown();
    return exit_code;
}
