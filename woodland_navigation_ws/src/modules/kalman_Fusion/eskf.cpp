#include "eskf.hpp"

#include <Eigen/Cholesky>

#include <cmath>

namespace woodland
{
namespace
{
using Vector3 = Eskf::Vector3;
using Matrix3 = Eskf::Matrix3;
using Quaternion = Eskf::Quaternion;
using Covariance = Eskf::Covariance;
using ErrorVector = Eigen::Matrix<double, Eskf::kStateSize, 1>;
}  // namespace

Eskf::Eskf(const NoiseParameters &noise, double gravity)
    : noise_(noise), gravity_(0.0, 0.0, -gravity)
{
}

Matrix3 Eskf::skew(const Vector3 &vector)
{
    Matrix3 result;
    result << 0.0, -vector.z(), vector.y(),
        vector.z(), 0.0, -vector.x(),
        -vector.y(), vector.x(), 0.0;
    return result;
}

Quaternion Eskf::exp(const Vector3 &rotation_vector)
{
    const double angle = rotation_vector.norm();
    if (angle < 1e-10)
    {
        Quaternion result(1.0, 0.5 * rotation_vector.x(), 0.5 * rotation_vector.y(),
                          0.5 * rotation_vector.z());
        return result.normalized();
    }
    return Quaternion(Eigen::AngleAxisd(angle, rotation_vector / angle));
}

Vector3 Eskf::log(const Quaternion &quaternion)
{
    Quaternion q = quaternion.normalized();
    if (q.w() < 0.0)
    {
        q.coeffs() = -q.coeffs();  // shortest rotation
    }
    const Vector3 vector = q.vec();
    const double norm = vector.norm();
    if (norm < 1e-12)
    {
        return 2.0 * vector;
    }
    return (2.0 * std::atan2(norm, q.w()) / norm) * vector;
}

void Eskf::initialize(const Vector3 &mean_accel, const Vector3 &mean_gyro,
                      const InitialSigma &sigma)
{
    // At rest the accelerometer measures R^T * (-g): the "up" direction in the
    // body frame. Choose roll and pitch so that R maps it onto world +z.
    const double roll = std::atan2(mean_accel.y(), mean_accel.z());
    const double pitch = std::atan2(
        -mean_accel.x(), std::hypot(mean_accel.y(), mean_accel.z()));
    orientation_ = Quaternion(Eigen::AngleAxisd(pitch, Vector3::UnitY()) *
                              Eigen::AngleAxisd(roll, Vector3::UnitX()));
    orientation_.normalize();

    position_.setZero();
    velocity_.setZero();
    gyro_bias_ = mean_gyro;
    // Whatever is left after removing gravity is attributed to the bias (this
    // only captures the component along "up"; the rest is tilt).
    accel_bias_ = mean_accel - orientation_.conjugate() * (-gravity_);

    covariance_.setZero();
    covariance_.block<3, 3>(kP, kP).diagonal().setConstant(sigma.position * sigma.position);
    covariance_.block<3, 3>(kV, kV).diagonal().setConstant(sigma.velocity * sigma.velocity);
    covariance_(kTheta + 0, kTheta + 0) = sigma.tilt * sigma.tilt;
    covariance_(kTheta + 1, kTheta + 1) = sigma.tilt * sigma.tilt;
    covariance_(kTheta + 2, kTheta + 2) = sigma.yaw * sigma.yaw;
    covariance_.block<3, 3>(kAccelBias, kAccelBias).diagonal().setConstant(
        sigma.accel_bias * sigma.accel_bias);
    covariance_.block<3, 3>(kGyroBias, kGyroBias).diagonal().setConstant(
        sigma.gyro_bias * sigma.gyro_bias);

    clone_valid_ = false;
    initialized_ = true;
}

void Eskf::predict(const Vector3 &accel, const Vector3 &gyro, double dt)
{
    if (!initialized_ || !(dt > 0.0) || !std::isfinite(dt) ||
        !accel.allFinite() || !gyro.allFinite())
    {
        return;
    }

    const Matrix3 rotation = orientation_.toRotationMatrix();
    const Vector3 accel_unbiased = accel - accel_bias_;
    const Vector3 gyro_unbiased = gyro - gyro_bias_;
    const Vector3 world_acceleration = rotation * accel_unbiased + gravity_;
    const Quaternion delta_rotation = exp(gyro_unbiased * dt);

    // Nominal-state kinematics.
    position_ += velocity_ * dt + 0.5 * world_acceleration * dt * dt;
    velocity_ += world_acceleration * dt;
    orientation_ = (orientation_ * delta_rotation).normalized();

    // Error-state transition Fx. The clone rows stay identity.
    Covariance transition = Covariance::Identity();
    transition.block<3, 3>(kP, kV) = Matrix3::Identity() * dt;
    transition.block<3, 3>(kV, kTheta) = -rotation * skew(accel_unbiased) * dt;
    transition.block<3, 3>(kV, kAccelBias) = -rotation * dt;
    transition.block<3, 3>(kTheta, kTheta) =
        delta_rotation.toRotationMatrix().transpose();
    transition.block<3, 3>(kTheta, kGyroBias) = -Matrix3::Identity() * dt;

    // Fi Qi Fi^T: the noise enters the velocity, angle and bias blocks. With
    // noise densities n, the discrete variances are n^2 * dt.
    Covariance process_noise = Covariance::Zero();
    const double accel_variance =
        noise_.accel_noise_density * noise_.accel_noise_density * dt;
    const double gyro_variance =
        noise_.gyro_noise_density * noise_.gyro_noise_density * dt;
    const double accel_bias_variance =
        noise_.accel_bias_random_walk * noise_.accel_bias_random_walk * dt;
    const double gyro_bias_variance =
        noise_.gyro_bias_random_walk * noise_.gyro_bias_random_walk * dt;
    process_noise.block<3, 3>(kV, kV).diagonal().setConstant(accel_variance);
    process_noise.block<3, 3>(kTheta, kTheta).diagonal().setConstant(gyro_variance);
    process_noise.block<3, 3>(kAccelBias, kAccelBias).diagonal().setConstant(
        accel_bias_variance);
    process_noise.block<3, 3>(kGyroBias, kGyroBias).diagonal().setConstant(
        gyro_bias_variance);

    covariance_ = transition * covariance_ * transition.transpose() + process_noise;
    symmetrize();
}

template <int Rows>
Eskf::UpdateResult Eskf::update(
    const Eigen::Matrix<double, Rows, 1> &residual,
    const Eigen::Matrix<double, Rows, kStateSize> &jacobian,
    const Eigen::Matrix<double, Rows, Rows> &noise,
    double gate)
{
    if (!initialized_ || !residual.allFinite() || !jacobian.allFinite() ||
        !noise.allFinite())
    {
        return UpdateResult::Invalid;
    }

    const Eigen::Matrix<double, Rows, Rows> innovation_covariance =
        jacobian * covariance_ * jacobian.transpose() + noise;
    const Eigen::LDLT<Eigen::Matrix<double, Rows, Rows>> solver(innovation_covariance);
    if (solver.info() != Eigen::Success || !solver.isPositive())
    {
        return UpdateResult::Invalid;
    }
    const double mahalanobis = residual.dot(solver.solve(residual));
    if (!std::isfinite(mahalanobis))
    {
        return UpdateResult::Invalid;
    }
    if (gate > 0.0 && mahalanobis > gate)
    {
        return UpdateResult::Gated;
    }

    // K = P H^T S^-1 (P and S are symmetric).
    const Eigen::Matrix<double, kStateSize, Rows> gain =
        solver.solve(jacobian * covariance_).transpose();
    const ErrorVector correction = gain * residual;

    // Joseph form keeps P symmetric positive semi-definite.
    const Covariance residual_map = Covariance::Identity() - gain * jacobian;
    covariance_ = residual_map * covariance_ * residual_map.transpose() +
                  gain * noise * gain.transpose();

    injectAndReset(correction);
    return UpdateResult::Accepted;
}

template Eskf::UpdateResult Eskf::update<3>(
    const Eigen::Matrix<double, 3, 1> &,
    const Eigen::Matrix<double, 3, Eskf::kStateSize> &,
    const Eigen::Matrix<double, 3, 3> &,
    double);

void Eskf::injectAndReset(const ErrorVector &correction)
{
    position_ += correction.segment<3>(kP);
    velocity_ += correction.segment<3>(kV);
    const Vector3 delta_theta = correction.segment<3>(kTheta);
    orientation_ = (orientation_ * exp(delta_theta)).normalized();
    accel_bias_ += correction.segment<3>(kAccelBias);
    gyro_bias_ += correction.segment<3>(kGyroBias);

    // Reset Jacobian G: the angle error is re-expressed about the corrected
    // orientation. The other blocks are identity.
    Covariance reset = Covariance::Identity();
    reset.block<3, 3>(kTheta, kTheta) = Matrix3::Identity() - skew(0.5 * delta_theta);
    if (clone_valid_)
    {
        const Vector3 delta_clone = correction.segment<3>(kCloneIndex);
        clone_orientation_ = (clone_orientation_ * exp(delta_clone)).normalized();
        reset.block<3, 3>(kCloneIndex, kCloneIndex) =
            Matrix3::Identity() - skew(0.5 * delta_clone);
    }
    covariance_ = reset * covariance_ * reset.transpose();
    symmetrize();
}

Eskf::UpdateResult Eskf::updateBodyVelocity(
    const Vector3 &measured_velocity, double variance, double gate)
{
    if (!(variance > 0.0))
    {
        return UpdateResult::Invalid;
    }
    const Matrix3 body_from_world = orientation_.toRotationMatrix().transpose();
    const Vector3 predicted = body_from_world * velocity_;
    Eigen::Matrix<double, 3, kStateSize> jacobian =
        Eigen::Matrix<double, 3, kStateSize>::Zero();
    jacobian.block<3, 3>(0, kV) = body_from_world;
    jacobian.block<3, 3>(0, kTheta) = skew(predicted);
    return update<3>(measured_velocity - predicted, jacobian,
                     Matrix3::Identity() * variance, gate);
}

Eskf::UpdateResult Eskf::updateRelativeRotation(
    const Quaternion &measured_delta, double variance, double gate)
{
    if (!clone_valid_ || !(variance > 0.0) || !measured_delta.coeffs().allFinite())
    {
        return UpdateResult::Invalid;
    }
    // dR_true = Exp(-dtheta_c) dR_hat Exp(dtheta), so the residual
    // Log(dR_hat^T dR_meas) ~= dtheta - dR_hat^T dtheta_c.
    const Quaternion predicted = clone_orientation_.conjugate() * orientation_;
    const Vector3 residual = log(predicted.conjugate() * measured_delta.normalized());
    Eigen::Matrix<double, 3, kStateSize> jacobian =
        Eigen::Matrix<double, 3, kStateSize>::Zero();
    jacobian.block<3, 3>(0, kTheta) = Matrix3::Identity();
    jacobian.block<3, 3>(0, kCloneIndex) = -predicted.toRotationMatrix().transpose();
    return update<3>(residual, jacobian, Matrix3::Identity() * variance, gate);
}

Eskf::UpdateResult Eskf::updateZeroVelocity(double variance, double gate)
{
    if (!(variance > 0.0))
    {
        return UpdateResult::Invalid;
    }
    Eigen::Matrix<double, 3, kStateSize> jacobian =
        Eigen::Matrix<double, 3, kStateSize>::Zero();
    jacobian.block<3, 3>(0, kV) = Matrix3::Identity();
    return update<3>(-velocity_, jacobian, Matrix3::Identity() * variance, gate);
}

Eskf::UpdateResult Eskf::updateZeroAngularRate(
    const Vector3 &measured_gyro, double variance, double gate)
{
    if (!(variance > 0.0))
    {
        return UpdateResult::Invalid;
    }
    Eigen::Matrix<double, 3, kStateSize> jacobian =
        Eigen::Matrix<double, 3, kStateSize>::Zero();
    jacobian.block<3, 3>(0, kGyroBias) = Matrix3::Identity();
    return update<3>(measured_gyro - gyro_bias_, jacobian,
                     Matrix3::Identity() * variance, gate);
}

void Eskf::cloneOrientation()
{
    if (!initialized_)
    {
        return;
    }
    clone_orientation_ = orientation_;
    // The clone error equals the current angle error, so copy its covariance
    // rows and columns (P_aug = J P J^T).
    covariance_.block<3, kStateSize>(kCloneIndex, 0) =
        covariance_.block<3, kStateSize>(kTheta, 0);
    covariance_.block<kStateSize, 3>(0, kCloneIndex) =
        covariance_.block<kStateSize, 3>(0, kTheta);
    covariance_.block<3, 3>(kCloneIndex, kCloneIndex) =
        covariance_.block<3, 3>(kTheta, kTheta);
    clone_valid_ = true;
}

void Eskf::invalidateClone()
{
    covariance_.block<3, kStateSize>(kCloneIndex, 0).setZero();
    covariance_.block<kStateSize, 3>(0, kCloneIndex).setZero();
    clone_valid_ = false;
}

void Eskf::resetVelocity(const Vector3 &body_velocity, double variance)
{
    velocity_ = orientation_ * body_velocity;
    covariance_.block<3, kStateSize>(kV, 0).setZero();
    covariance_.block<kStateSize, 3>(0, kV).setZero();
    covariance_.block<3, 3>(kV, kV) = Matrix3::Identity() * variance;
}

double Eskf::yaw() const
{
    const Matrix3 rotation = orientation_.toRotationMatrix();
    return std::atan2(rotation(1, 0), rotation(0, 0));
}

void Eskf::symmetrize()
{
    covariance_ = 0.5 * (covariance_ + covariance_.transpose());
}
}  // namespace woodland
