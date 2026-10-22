// Motion Estimation

// Input: Feature points (x, y, z, roll, pitch, yaw, timestamp(t_end))
//        Feature points translated into IMU frame
// Output: Motion data (dx, dy, dz, d_roll, d_pitch, d_yaw, t_start, t_end)

#include <iostream>
#include "motion_estimation.hpp"

int main()
{
    MotionEstimation::Features features;

    // Test data
    features.prior = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}, {0, 0, 0}, 1.0};
    features.current = {1.0, 2.0, 3.0, 0.1, 0.2, 0.3, {{0.866, -0.5, 0}, {0.5, 0.866, 0}, {0, 0, 1}}, {1, 2, 3}, 2.0};

    MotionEstimation::MotionOutput motion = MotionEstimation::calcMotion(features);

    std::cout << "Motion Delta -> dx: " << motion.dx << ", dy: " << motion.dy << ", dz: " << motion.dz << std::endl;
    std::cout << "Motion Delta -> roll: " << motion.roll << ", pitch: " << motion.pitch << ", yaw: " << motion.yaw << std::endl;
    std::cout << "Time interval: " << motion.t_start << " to " << motion.t_end << std::endl;
    return 0;
}