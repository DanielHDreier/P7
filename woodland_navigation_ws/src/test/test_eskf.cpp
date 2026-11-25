#include <gtest/gtest.h>

#include <Eigen/Eigenvalues>

#include <cmath>
#include <random>

#include "eskf.hpp"

using woodland::Eskf;
using Vector3 = Eskf::Vector3;
using Quaternion = Eskf::Quaternion;

namespace
{
constexpr double kGravity = 9.80665;
constexpr double kImuRate = 400.0;
constexpr double kCameraRate = 15.0;

bool covarianceIsValid(const Eskf::Covariance &covariance)
{
    if (!covariance.allFinite())
    {
        return false;
    }
    if ((covariance - covariance.transpose()).cwiseAbs().maxCoeff() > 1e-9)
    {
        return false;
    }
    const Eigen::SelfAdjointEigenSolver<Eskf::Covariance> solver(covariance);
    return solver.eigenvalues().minCoeff() > -1e-12;
}

double wrapAngle(double angle)
{
    return std::remainder(angle, 2.0 * M_PI);
}
}  // namespace

TEST(Eskf, ExpLogRoundTrip)
{
    const Vector3 rotation(0.3, -0.2, 1.1);
    EXPECT_LT((Eskf::log(Eskf::exp(rotation)) - rotation).norm(), 1e-12);
    const Vector3 tiny(1e-12, -2e-12, 3e-12);
    EXPECT_LT((Eskf::log(Eskf::exp(tiny)) - tiny).norm(), 1e-15);
}

TEST(Eskf, InitializeLevelsFromGravity)
{
    Eskf filter;
    // Body tilted: roll 0.1, pitch -0.05.
    const Quaternion truth(Eigen::AngleAxisd(-0.05, Vector3::UnitY()) *
                           Eigen::AngleAxisd(0.1, Vector3::UnitX()));
    const Vector3 accel = truth.conjugate() * Vector3(0.0, 0.0, kGravity);
    filter.initialize(accel, Vector3(0.01, -0.02, 0.003));
    EXPECT_LT(Eskf::log(truth.conjugate() * filter.orientation()).norm(), 1e-9);
    EXPECT_NEAR(filter.yaw(), 0.0, 1e-9);
    EXPECT_LT((filter.gyroBias() - Vector3(0.01, -0.02, 0.003)).norm(), 1e-12);
    EXPECT_LT(filter.accelBias().norm(), 1e-9);
}

TEST(Eskf, VelocityUpdateSatisfiesMeasurement)
{
    Eskf filter;
    const Quaternion tilt(Eigen::AngleAxisd(0.4, Vector3::UnitZ()) *
                          Eigen::AngleAxisd(0.05, Vector3::UnitX()));
    filter.initialize(tilt.conjugate() * Vector3(0.0, 0.0, kGravity), Vector3::Zero());
    filter.resetVelocity(Vector3::Zero(), 1.0);
    const Vector3 measurement(0.4, -0.1, 0.02);
    ASSERT_EQ(filter.updateBodyVelocity(measurement, 1e-8, 0.0),
              Eskf::UpdateResult::Accepted);
    const Vector3 predicted = filter.orientation().conjugate() * filter.velocity();
    EXPECT_LT((predicted - measurement).norm(), 1e-4);
    EXPECT_TRUE(covarianceIsValid(filter.covariance()));
}

TEST(Eskf, RelativeRotationUpdateReducesResidual)
{
    Eskf filter;
    filter.initialize(Vector3(0.0, 0.0, kGravity), Vector3::Zero());
    filter.cloneOrientation();

    // The robot turns 0.3 rad around z, but the filter's gyro reads 10 % low.
    const double dt = 1.0 / kImuRate;
    const double true_rate = 0.3;
    for (int i = 0; i < static_cast<int>(kImuRate); ++i)
    {
        filter.predict(Vector3(0.0, 0.0, kGravity), Vector3(0.0, 0.0, 0.9 * true_rate), dt);
    }
    const Quaternion measured = Eskf::exp(Vector3(0.0, 0.0, true_rate));
    // The clone was taken at identity, so the predicted increment is the
    // current orientation.
    const auto residual = [&]() {
        return Eskf::log(filter.orientation().conjugate() * measured).norm();
    };
    const double before = residual();
    ASSERT_EQ(filter.updateRelativeRotation(measured, 1e-6, 0.0),
              Eskf::UpdateResult::Accepted);
    const double after = residual();
    EXPECT_GT(before, 0.02);
    EXPECT_LT(after, 0.2 * before);
    // The rotation error must partly be explained by the gyro bias.
    EXPECT_LT(filter.gyroBias().z(), 0.0);
    EXPECT_TRUE(covarianceIsValid(filter.covariance()));
}

TEST(Eskf, StationaryWithZeroUpdatesStaysPutAndLearnsGyroBias)
{
    std::mt19937 generator(1);
    std::normal_distribution<double> accel_noise(0.0, 0.05);
    std::normal_distribution<double> gyro_noise(0.0, 0.003);

    const Vector3 gyro_bias(0.01, -0.02, 0.005);
    const Quaternion truth(Eigen::AngleAxisd(0.03, Vector3::UnitX()));
    const Vector3 specific_force = truth.conjugate() * Vector3(0.0, 0.0, kGravity);

    Eskf filter;
    // Initialise with a poor bias guess to check that ZARU corrects it.
    filter.initialize(specific_force, Vector3::Zero());

    const double dt = 1.0 / kImuRate;
    const int steps_per_frame = static_cast<int>(kImuRate / kCameraRate);
    for (int step = 0; step < static_cast<int>(60.0 * kImuRate); ++step)
    {
        const Vector3 accel =
            specific_force + Vector3(accel_noise(generator), accel_noise(generator),
                                     accel_noise(generator));
        const Vector3 gyro =
            gyro_bias + Vector3(gyro_noise(generator), gyro_noise(generator),
                                gyro_noise(generator));
        filter.predict(accel, gyro, dt);
        if (step % steps_per_frame == 0)
        {
            filter.updateZeroVelocity(4e-4, 0.0);
            filter.updateZeroAngularRate(gyro, 1e-4, 0.0);
        }
    }

    EXPECT_LT(filter.position().norm(), 0.01);
    EXPECT_LT((filter.gyroBias() - gyro_bias).norm(), 2e-3);
    EXPECT_LT(Eskf::log(truth.conjugate() * filter.orientation()).head<2>().norm(), 0.01);
    EXPECT_TRUE(covarianceIsValid(filter.covariance()));
}

TEST(Eskf, TracksTurningMotionWithVisualUpdates)
{
    std::mt19937 generator(2);
    std::normal_distribution<double> accel_noise(0.0, 0.05);
    std::normal_distribution<double> gyro_noise(0.0, 0.003);
    std::normal_distribution<double> velocity_noise(0.0, 0.03);
    std::normal_distribution<double> rotation_noise(0.0, 0.003);

    const double speed = 0.5;
    const double yaw_rate = 0.2;
    const Vector3 gyro_bias(0.002, -0.001, 0.01);
    const Vector3 accel_bias(0.05, -0.03, 0.02);

    Eskf filter;
    filter.initialize(Vector3(0.0, 0.0, kGravity) + accel_bias, gyro_bias);
    filter.resetVelocity(Vector3(speed, 0.0, 0.0), 0.01);

    Vector3 true_position = Vector3::Zero();
    double true_yaw = 0.0;
    double clone_yaw = 0.0;
    filter.cloneOrientation();

    const double dt = 1.0 / kImuRate;
    const int steps_per_frame = static_cast<int>(kImuRate / kCameraRate);
    int accepted = 0;
    for (int step = 1; step <= static_cast<int>(30.0 * kImuRate); ++step)
    {
        // Constant-speed circle: centripetal acceleration along body +y.
        const Vector3 accel = Vector3(0.0, speed * yaw_rate, kGravity) + accel_bias +
                              Vector3(accel_noise(generator), accel_noise(generator),
                                      accel_noise(generator));
        const Vector3 gyro = Vector3(0.0, 0.0, yaw_rate) + gyro_bias +
                             Vector3(gyro_noise(generator), gyro_noise(generator),
                                     gyro_noise(generator));
        filter.predict(accel, gyro, dt);

        true_position += dt * speed * Vector3(std::cos(true_yaw), std::sin(true_yaw), 0.0);
        true_yaw += yaw_rate * dt;

        if (step % steps_per_frame == 0)
        {
            const Vector3 measured_velocity =
                Vector3(speed, 0.0, 0.0) +
                Vector3(velocity_noise(generator), velocity_noise(generator),
                        velocity_noise(generator));
            if (filter.updateBodyVelocity(measured_velocity, 0.03 * 0.03, 11.34) ==
                Eskf::UpdateResult::Accepted)
            {
                ++accepted;
            }
            const Quaternion measured_delta =
                Eskf::exp(Vector3(0.0, 0.0, true_yaw - clone_yaw)) *
                Eskf::exp(Vector3(rotation_noise(generator), rotation_noise(generator),
                                  rotation_noise(generator)));
            filter.updateRelativeRotation(measured_delta, 0.003 * 0.003, 11.34);
            filter.cloneOrientation();
            clone_yaw = true_yaw;
        }
    }

    const int frames = static_cast<int>(30.0 * kCameraRate);
    EXPECT_GT(accepted, frames * 9 / 10);
    // Yaw is only observed through rates (gyro and VO increments), so its error
    // is a random walk: check it against the filter's own 3-sigma bound. A
    // 20-seed Monte Carlo run of this scenario gave a mean NEES of ~1.3.
    const auto &covariance = filter.covariance();
    const double yaw_sigma = std::sqrt(covariance(Eskf::kTheta + 2, Eskf::kTheta + 2));
    const double gyro_bias_sigma =
        std::sqrt(covariance(Eskf::kGyroBias + 2, Eskf::kGyroBias + 2));
    EXPECT_LT(std::abs(wrapAngle(filter.yaw() - true_yaw)), 3.0 * yaw_sigma);
    EXPECT_LT(yaw_sigma, 0.1);
    EXPECT_LT(std::abs(filter.gyroBias().z() - gyro_bias.z()), 3.0 * gyro_bias_sigma);
    EXPECT_LT(gyro_bias_sigma, 5e-3);
    EXPECT_LT((filter.position().head<2>() - true_position.head<2>()).norm(), 0.3);
    EXPECT_LT(std::abs(filter.position().z()), 0.1);
    EXPECT_TRUE(covarianceIsValid(filter.covariance()));
}
