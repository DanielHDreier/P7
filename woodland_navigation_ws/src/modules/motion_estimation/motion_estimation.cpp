// Motion Estimation

// Input: Feature points (x, y, z, timestamp(t))
//        Feature points translated into IMU frame
// Output: Motion data (dx, dy, dz, vx, vy, vz, t_start, t_end)

#include <iostream>
#include "motion_estimation.hpp"

int main()
{
    MotionEstimation::Features features;

    // Test data
    features.current = {0.0, 0.0, 0.0, 0.0};
    features.prior = {1.0, 2.0, 3.0, 0.1};

    MotionEstimation::MotionOutput motion = MotionEstimation::calcMotion(features);

    std::cout << "Motion Delta -> dx: " << motion.dx << ", dy: " << motion.dy << ", dz: " << motion.dz << std::endl;
    std::cout << "Motion Velocity -> vx: " << motion.vx << ", vy: " << motion.vy << ", vz: " << motion.vz << std::endl;
    std::cout << "Time interval: " << motion.t_start << " to " << motion.t_end << std::endl;
    return 0;
}