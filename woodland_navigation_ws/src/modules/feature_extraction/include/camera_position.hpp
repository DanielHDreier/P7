#pragma once

#include <array>

using Matrix3 = std::array<std::array<double, 3>, 3>;
using Vector3 = std::array<double, 3>;

class Camera
{
public:
    // theta is measured from the RC car's top and the camera mount.
    Camera(double theta, bool is_camera_left);

    static Matrix3 pitch_rotation(double theta);

    Vector3 translation_vector{};
    Matrix3 rotation_matrix{};

private:
    bool is_camera_left;
    double theta;
    const double T[3] = {-0.045, 0.0, -0.1765};
    const double camera_d = 0.06;
    const double d_z = 0.028;
};

// Transform a point from the camera coordinate frame into the IMU/RC-car
// coordinate frame.
Vector3 cameraFrameToIMU(
    const Vector3 &point_camera,
    const Camera &camera);