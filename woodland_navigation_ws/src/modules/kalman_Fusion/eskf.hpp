#pragma once

// 3D error-state Kalman filter (ESKF) for visual-inertial odometry.
//
// Follows J. Sola, "Quaternion kinematics for the error-state Kalman filter":
//   nominal state  x  = [p, v, q, a_b, w_b]          (16 values)
//   error state    dx = [dp, dv, dtheta, da_b, dw_b] (15 values)
//   true state     x_t = x (+) dx, with q_t = q * Exp(dtheta) (local error)
// The calibrated IMU drives the prediction (P = Fx P Fx^T + Fi Qi Fi^T). Visual
// odometry corrects it with the body-frame velocity and the relative rotation
// between consecutive camera frames. The relative rotation uses one cloned
// orientation error (stochastic cloning), so the full covariance is 18 x 18.
// After each correction the error is injected into the nominal state and reset.

#include <Eigen/Core>
#include <Eigen/Geometry>

namespace woodland
{
struct EskfNoiseParameters
{
    double accel_noise_density = 0.05;       // m/s^2/sqrt(Hz)
    double gyro_noise_density = 0.003;       // rad/s/sqrt(Hz)
    double accel_bias_random_walk = 1e-3;    // m/s^3/sqrt(Hz)
    double gyro_bias_random_walk = 1e-4;     // rad/s^2/sqrt(Hz)
};

struct EskfInitialSigma
{
    double position = 1e-3;     // m
    double velocity = 0.05;     // m/s
    double tilt = 0.02;         // rad (roll, pitch)
    double yaw = 1e-3;          // rad; yaw is defined as zero at start
    double accel_bias = 0.1;    // m/s^2
    double gyro_bias = 0.01;    // rad/s
};

class Eskf
{
public:
    static constexpr int kErrorSize = 15;
    static constexpr int kCloneIndex = 15;
    static constexpr int kStateSize = 18;  // error state + orientation clone

    // Error-state block offsets.
    static constexpr int kP = 0;
    static constexpr int kV = 3;
    static constexpr int kTheta = 6;
    static constexpr int kAccelBias = 9;
    static constexpr int kGyroBias = 12;

    using Vector3 = Eigen::Vector3d;
    using Matrix3 = Eigen::Matrix3d;
    using Quaternion = Eigen::Quaterniond;
    using Covariance = Eigen::Matrix<double, kStateSize, kStateSize>;

    using NoiseParameters = EskfNoiseParameters;
    using InitialSigma = EskfInitialSigma;

    enum class UpdateResult
    {
        Accepted,
        Gated,
        Invalid
    };

    explicit Eskf(const NoiseParameters &noise = NoiseParameters{},
                  double gravity = 9.80665);

    // Initialise from averaged stationary IMU samples. Roll and pitch come from
    // the gravity direction, yaw is zero and the gyro bias is the mean rate.
    void initialize(const Vector3 &mean_accel, const Vector3 &mean_gyro,
                    const InitialSigma &sigma = InitialSigma{});

    bool initialized() const { return initialized_; }

    // Propagate with one calibrated IMU sample (Eq 7).
    void predict(const Vector3 &accel, const Vector3 &gyro, double dt);

    // Body-frame velocity of the base origin, h(x) = R^T v.
    UpdateResult updateBodyVelocity(const Vector3 &measured_velocity,
                                    double variance, double gate);

    // Relative body rotation since the clone, h(x) = R_c^T R.
    UpdateResult updateRelativeRotation(const Quaternion &measured_delta,
                                        double variance, double gate);

    // Zero-velocity update (world velocity is zero).
    UpdateResult updateZeroVelocity(double variance, double gate);

    // Zero angular-rate update: while stationary the gyro reading is the bias.
    UpdateResult updateZeroAngularRate(const Vector3 &measured_gyro,
                                       double variance, double gate);

    // Copy the current orientation (and its error covariance) into the clone.
    void cloneOrientation();
    bool cloneValid() const { return clone_valid_; }
    void invalidateClone();

    // Set the world velocity from a body-frame value and make it uncertain.
    void resetVelocity(const Vector3 &body_velocity, double variance);

    const Vector3 &position() const { return position_; }
    const Vector3 &velocity() const { return velocity_; }
    const Quaternion &orientation() const { return orientation_; }
    const Vector3 &accelBias() const { return accel_bias_; }
    const Vector3 &gyroBias() const { return gyro_bias_; }
    const Covariance &covariance() const { return covariance_; }
    double yaw() const;

    // Generic Kalman correction (Eq 8) followed by injection and reset (Eq 9).
    template <int Rows>
    UpdateResult update(const Eigen::Matrix<double, Rows, 1> &residual,
                        const Eigen::Matrix<double, Rows, kStateSize> &jacobian,
                        const Eigen::Matrix<double, Rows, Rows> &noise,
                        double gate);

    static Matrix3 skew(const Vector3 &vector);
    static Quaternion exp(const Vector3 &rotation_vector);
    static Vector3 log(const Quaternion &quaternion);

private:
    void injectAndReset(const Eigen::Matrix<double, kStateSize, 1> &correction);
    void symmetrize();

    NoiseParameters noise_;
    Vector3 gravity_;
    bool initialized_{false};
    bool clone_valid_{false};

    Vector3 position_{Vector3::Zero()};
    Vector3 velocity_{Vector3::Zero()};
    Quaternion orientation_{Quaternion::Identity()};
    Vector3 accel_bias_{Vector3::Zero()};
    Vector3 gyro_bias_{Vector3::Zero()};
    Quaternion clone_orientation_{Quaternion::Identity()};
    Covariance covariance_{Covariance::Zero()};
};
}  // namespace woodland
