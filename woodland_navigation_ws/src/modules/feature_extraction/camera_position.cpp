// Transformation matrix of the Camera frame into IMU/RC_car frame
// XYZ coordinate system: X forward, Y left, Z up
// Y-axis(pitch) Rotation is clockwise around a pivot point

#include <cmath>
#include <array>
#include <iostream>

using Matrix3 = std::array<std::array<double, 3>, 3>;
using Vector3 = std::array<double, 3>;

bool print = false;

class Camera
{
public:
    // theta is negative to make the rotation clockwise and the 90 degree offset is to be able to measure the angle from the RC car's top and the camera's mount
    Camera(double theta, bool is_camera_left) : theta(-theta + 90.0 * M_PI / 180.0), is_camera_left(is_camera_left)
    {
        const double lens_offset = is_camera_left ? camera_d : -camera_d;

        // d_z is the distance from the pivot of the camera rotation
        translation_vector = {
            T[0] + d_z * std::sin(this->theta),
            T[1] + lens_offset,
            T[2] + d_z - d_z * std::cos(this->theta)};

        rotation_matrix = pitch_rotation(this->theta);
    } // this->theta or it uses the input theta which is not negative

    static Matrix3 pitch_rotation(double theta) // rotation around Y
    {
        return {{{{std::cos(theta), 0, std::sin(theta)}},
                 {{0, 1, 0}},
                 {{-std::sin(theta), 0, std::cos(theta)}}}};
    }

    Vector3 translation_vector{};
    Matrix3 rotation_matrix{};

private:
    bool is_camera_left;
    double theta;
    const double T[3] = {-0.045, 0.0, -0.1765}; // translation from camera center to IMU at theta = 0               NOTE!!! : this is without added z translation of the IMU module center and mounting offset
    const double camera_d = 0.06;               // camera offset from camera center in both directions of Y
    const double d_z = 0.028;                   // circle radius (pivot to camera center)
};

int main(double theta_degree = 0.0) // Change the angle(degree) here //
{
    const double theta = theta_degree * M_PI / 180.0;
    Camera right_cam(theta, false);
    Camera left_cam(theta, true);

    if (print)
    {
        std::cout << "Right Cam Rotation Matrix:\n"
                  << "X: " << right_cam.translation_vector[0] << ", Y: " << right_cam.translation_vector[1] << ", Z: " << right_cam.translation_vector[2] << "\n";

        std::cout << "Right Cam Rotation Matrix:\n";
        for (const auto &row : right_cam.rotation_matrix)
        {
            for (const auto &val : row)
            {
                std::cout << val << " ";
            }
            std::cout << "\n";
        }

        std::cout << "Left Cam Rotation Matrix:\n"
                  << "X: " << left_cam.translation_vector[0] << ", Y: " << left_cam.translation_vector[1] << ", Z: " << left_cam.translation_vector[2] << "\n";
        std::cout << "Left Cam Rotation Matrix:\n";
        for (const auto &row : left_cam.rotation_matrix)
        {
            for (const auto &val : row)
            {
                std::cout << val << " ";
            }
            std::cout << "\n";
        }
    }

    return 0;
}