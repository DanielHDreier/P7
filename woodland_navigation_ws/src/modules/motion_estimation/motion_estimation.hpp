#pragma once

#include <array>
#include <cstddef>
#include <vector>

namespace MotionEstimation
{
struct MotionOutput
{
    double dx = 0.0;
    double dy = 0.0;
    double dz = 0.0;
    double vx = 0.0;
    double vy = 0.0;
    double vz = 0.0;
    double t_start = 0.0;
    double t_end = 0.0;
    std::size_t inlier_count = 0;
    bool valid = false;
    std::array<double, 36> covariance{};
};

MotionOutput estimateMotion(
    const std::vector<float> &previous_x,
    const std::vector<float> &previous_y,
    const std::vector<float> &previous_z,
    const std::vector<float> &previous_descriptors,
    int previous_descriptor_rows,
    int previous_descriptor_cols,
    const std::vector<float> &current_x,
    const std::vector<float> &current_y,
    const std::vector<float> &current_z,
    const std::vector<float> &current_descriptors,
    int descriptor_rows,
    int descriptor_cols,
    double previous_time,
    double current_time,
    double fx,
    double fy,
    double cx,
    double cy);
}
