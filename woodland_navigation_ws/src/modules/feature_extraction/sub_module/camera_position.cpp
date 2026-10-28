// Transformation matrix of the camera frame into the IMU/RC car frame.
// XYZ coordinate system: X forward, Y left, Z up.

#include "camera_position.hpp"

#include <cmath>

Camera::Camera(double theta_degrees, bool is_camera_left)
    : theta(-theta_degrees * M_PI / 180.0 + 90.0 * M_PI / 180.0),
      is_camera_left(is_camera_left)
{
    const double lens_offset = is_camera_left ? camera_d : -camera_d;

    translation_vector = {
        T[0] + d_z * std::sin(theta),
        T[1] + lens_offset,
        T[2] + d_z - d_z * std::cos(theta)};

    rotation_matrix = pitch_rotation(theta);
}

Matrix3 Camera::pitch_rotation(double theta)
{
    return {{{{std::cos(theta), 0, std::sin(theta)}},
              {{0, 1, 0}},
              {{-std::sin(theta), 0, std::cos(theta)}}}};
}

Vector3 cameraFrameToIMU(
    const Vector3 &point_camera,
    const Camera &camera)
{
    return {
        camera.rotation_matrix[0][0] * point_camera[0] +
            camera.rotation_matrix[0][1] * point_camera[1] +
            camera.rotation_matrix[0][2] * point_camera[2] +
            camera.translation_vector[0],
        camera.rotation_matrix[1][0] * point_camera[0] +
            camera.rotation_matrix[1][1] * point_camera[1] +
            camera.rotation_matrix[1][2] * point_camera[2] +
            camera.translation_vector[1],
        camera.rotation_matrix[2][0] * point_camera[0] +
            camera.rotation_matrix[2][1] * point_camera[1] +
            camera.rotation_matrix[2][2] * point_camera[2] +
            camera.translation_vector[2]};
}
