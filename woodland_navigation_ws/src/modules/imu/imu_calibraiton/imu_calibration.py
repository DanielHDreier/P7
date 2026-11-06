#!/usr/bin/env python3
"""Fit accelerometer and gyroscope calibration from a continuous raw CSV."""

import argparse
from pathlib import Path

import numpy as np
from scipy.ndimage import uniform_filter1d
from scipy.optimize import least_squares

GRAVITY = 9.816
ACCEL_NOMINAL_SCALE = GRAVITY / 16384.0
GYRO_NOMINAL_SCALE = np.deg2rad(1.0) / 131.0


def load_recording(path):
    data = np.loadtxt(path, delimiter=",", skiprows=1)
    if data.ndim != 2 or data.shape[1] != 8 or data.shape[0] < 100:
        raise ValueError("Expected timestamp_ns and seven raw sensor columns in the CSV")
    if not np.all(np.isfinite(data)):
        raise ValueError("Recording contains non-finite values")

    time = (data[:, 0] - data[0, 0]) * 1e-9
    if np.any(np.diff(time) <= 0.0):
        raise ValueError("CSV timestamps must be strictly increasing")
    return time, data[:, 1:4], data[:, 4:7]


def moving_variance_metric(accel, window_samples):
    window_samples = max(3, window_samples | 1)
    mean = uniform_filter1d(accel, size=window_samples, axis=0, mode="nearest")
    mean_square = uniform_filter1d(
        accel * accel, size=window_samples, axis=0, mode="nearest"
    )
    variance = np.maximum(mean_square - mean * mean, 0.0)
    return np.sum(variance * variance, axis=1)


def static_intervals(mask, time, min_duration):
    indices = np.flatnonzero(mask)
    if indices.size == 0:
        return []
    splits = np.flatnonzero(np.diff(indices) > 1) + 1
    groups = np.split(indices, splits)
    return [
        (int(group[0]), int(group[-1]))
        for group in groups
        if time[group[-1]] - time[group[0]] >= min_duration
    ]


def accel_matrix_from_params(params):
    return np.array(
        [
            [params[3], params[6], params[7]],
            [0.0, params[4], params[8]],
            [0.0, 0.0, params[5]],
        ]
    )


def fit_accelerometer(static_means):
    initial = np.array(
        [0.0, 0.0, 0.0, ACCEL_NOMINAL_SCALE, ACCEL_NOMINAL_SCALE,
         ACCEL_NOMINAL_SCALE, 0.0, 0.0, 0.0]
    )
    lower = np.array(
        [-32768.0] * 3 + [1e-9] * 3 + [-1e-2] * 3
    )
    upper = np.array(
        [32767.0] * 3 + [1e-2] * 6
    )

    def residual(params):
        corrected = (static_means - params[:3]) @ accel_matrix_from_params(params).T
        return np.linalg.norm(corrected, axis=1) - GRAVITY

    result = least_squares(
        residual,
        initial,
        bounds=(lower, upper),
        loss="soft_l1",
        f_scale=0.05,
        max_nfev=2000,
    )
    if not result.success or not np.all(np.isfinite(result.x)):
        raise ValueError(f"Accelerometer fit failed: {result.message}")
    return result.x[:3], accel_matrix_from_params(result.x), residual(result.x)


def distinct_orientations(intervals, accel, accel_bias, accel_matrix):
    selected = []
    unit_vectors = []
    cos_minimum_separation = np.cos(np.deg2rad(5.0))
    for start, end in intervals:
        mean = np.mean(accel[start : end + 1], axis=0)
        corrected = accel_matrix @ (mean - accel_bias)
        magnitude = np.linalg.norm(corrected)
        if magnitude <= 1e-9:
            continue
        unit = corrected / magnitude
        if all(float(unit @ prior) < cos_minimum_separation for prior in unit_vectors):
            selected.append((start, end))
            unit_vectors.append(unit)
    return selected, np.asarray(unit_vectors)


def quat_multiply(left, right):
    w, x, y, z = left
    a, b, c, d = right
    return np.array(
        [
            w * a - x * b - y * c - z * d,
            w * b + x * a + y * d - z * c,
            w * c - x * d + y * a + z * b,
            w * d + x * c - y * b + z * a,
        ]
    )


def quat_derivative(quaternion, angular_velocity):
    return 0.5 * quat_multiply(
        quaternion, np.array([0.0, *angular_velocity])
    )


def integrate_rk4(time, gyro_raw, bias, matrix):
    quaternion = np.array([1.0, 0.0, 0.0, 0.0])
    angular_velocity = (gyro_raw - bias) @ matrix.T
    for index, dt in enumerate(np.diff(time)):
        if dt <= 0.0 or dt > 0.1:
            raise ValueError("Recording has an invalid or excessive gyro timestamp gap")
        first = angular_velocity[index]
        last = angular_velocity[index + 1]
        middle = 0.5 * (first + last)
        k1 = quat_derivative(quaternion, first)
        k2 = quat_derivative(quaternion + 0.5 * dt * k1, middle)
        k3 = quat_derivative(quaternion + 0.5 * dt * k2, middle)
        k4 = quat_derivative(quaternion + dt * k3, last)
        quaternion += (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4)
        quaternion /= np.linalg.norm(quaternion)
    return quaternion


def rotate_inverse(quaternion, vector):
    conjugate = quaternion * np.array([1.0, -1.0, -1.0, -1.0])
    rotated = quat_multiply(
        quat_multiply(conjugate, np.array([0.0, *vector])), quaternion
    )
    return rotated[1:]


def make_transitions(time, accel, gyro, intervals, accel_bias, accel_matrix):
    transitions = []
    unit_vectors = []
    centers = []
    minimum_separation = np.cos(np.deg2rad(5.0))

    for start, end in intervals:
        center = (start + end) // 2
        mean_accel = np.mean(accel[start : end + 1], axis=0)
        corrected = accel_matrix @ (mean_accel - accel_bias)
        magnitude = np.linalg.norm(corrected)
        if magnitude <= 1e-9:
            continue
        unit = corrected / magnitude
        if unit_vectors and any(
            float(unit @ previous) >= minimum_separation for previous in unit_vectors
        ):
            continue
        centers.append(center)
        unit_vectors.append(unit)

    for index in range(len(centers) - 1):
        start, end = centers[index], centers[index + 1]
        if end - start < 2:
            continue
        transitions.append(
            (
                time[start : end + 1],
                gyro[start : end + 1],
                unit_vectors[index],
                unit_vectors[index + 1],
            )
        )
    return transitions


def fit_gyroscope(transitions, gyro_bias):
    initial = np.eye(3).reshape(-1) * GYRO_NOMINAL_SCALE
    dynamic_samples = np.vstack([samples for _, samples, _, _ in transitions])
    excitation = dynamic_samples - gyro_bias
    singular_values = np.linalg.svd(excitation, compute_uv=False)
    if singular_values[0] <= 0.0 or singular_values[-1] / singular_values[0] < 1e-3:
        raise ValueError(
            "Gyro motion does not excite all three axes; repeat calibration with "
            "rotations around all axes"
        )

    def residual(flat_matrix):
        matrix = flat_matrix.reshape(3, 3)
        errors = []
        for time, samples, gravity_start, gravity_end in transitions:
            quaternion = integrate_rk4(time, samples, gyro_bias, matrix)
            predicted = rotate_inverse(quaternion, gravity_start)
            errors.extend(predicted - gravity_end)
        return np.asarray(errors)

    result = least_squares(
        residual,
        initial,
        loss="soft_l1",
        f_scale=0.02,
        max_nfev=200,
    )
    if not result.success or not np.all(np.isfinite(result.x)):
        raise ValueError(f"Gyroscope fit failed: {result.message}")
    errors = residual(result.x).reshape(-1, 3)
    matrix = result.x.reshape(3, 3)
    return matrix, float(np.sqrt(np.mean(errors * errors))), result


def write_ros_parameters(path, accel_bias, accel_matrix, gyro_bias, gyro_matrix):
    def values(items):
        def format_value(value):
            formatted = f"{float(value):.12g}"
            return formatted if any(character in formatted for character in ".eE") else f"{formatted}.0"

        return "[" + ", ".join(format_value(value) for value in items) + "]"

    content = (
        "imu_node:\n"
        "  ros__parameters:\n"
        f"    accel_bias_counts: {values(accel_bias)}\n"
        f"    accel_matrix: {values(accel_matrix.reshape(-1))}\n"
        f"    gyro_bias_counts: {values(gyro_bias)}\n"
        f"    gyro_matrix: {values(gyro_matrix.reshape(-1))}\n"
    )
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")


def calibrate(args):
    time, accel, gyro = load_recording(args.input)
    if time[-1] < args.initial_seconds + args.static_window_seconds:
        raise ValueError("Recording is too short for the initial stationary interval")
    sample_period = float(np.median(np.diff(time)))
    window_samples = max(3, round(args.static_window_seconds / sample_period))
    variance_metric = moving_variance_metric(accel, window_samples)
    initial_mask = time <= args.initial_seconds
    if np.count_nonzero(initial_mask) < window_samples:
        raise ValueError("Initial stationary interval contains too few samples")
    initial_variance = np.var(accel[initial_mask], axis=0)
    initial_metric = float(initial_variance @ initial_variance)
    if not np.isfinite(initial_metric) or initial_metric <= 0.0:
        raise ValueError("Could not estimate initial accelerometer noise")

    candidates = []
    for multiplier in range(1, args.max_threshold_multiplier + 1):
        mask = (variance_metric <= multiplier * initial_metric) & (
            time >= args.initial_seconds
        )
        intervals = static_intervals(mask, time, args.minimum_static_seconds)
        if len(intervals) < 9:
            continue
        means = np.asarray(
            [np.mean(accel[start : end + 1], axis=0) for start, end in intervals]
        )
        if np.linalg.matrix_rank(means - means.mean(axis=0)) < 3:
            continue
        accel_bias, accel_matrix, errors = fit_accelerometer(means)
        selected, _ = distinct_orientations(
            intervals, accel, accel_bias, accel_matrix
        )
        if len(selected) < 9:
            continue
        candidates.append(
            (
                float(np.sqrt(np.mean(errors * errors))),
                multiplier,
                selected,
                accel_bias,
                accel_matrix,
            )
        )

    if not candidates:
        raise ValueError(
            "Found fewer than nine distinct static orientations. Record at least "
            "36 varied poses, holding each still for four seconds."
        )
    accel_rmse, threshold, intervals, accel_bias, accel_matrix = min(
        candidates, key=lambda candidate: candidate[0]
    )

    gyro_bias = np.mean(gyro[initial_mask], axis=0)
    # Limit integration work while retaining the paper's RK4 quaternion integration.
    stride = max(1, round(0.02 / sample_period))
    decimated_transitions = []
    for transition_time, transition_gyro, gravity_start, gravity_end in make_transitions(
        time, accel, gyro, intervals, accel_bias, accel_matrix
    ):
        selected = np.arange(0, transition_time.size, stride)
        if selected[-1] != transition_time.size - 1:
            selected = np.append(selected, transition_time.size - 1)
        decimated_transitions.append(
            (
                transition_time[selected],
                transition_gyro[selected],
                gravity_start,
                gravity_end,
            )
        )

    if len(decimated_transitions) < 8:
        raise ValueError("Too few distinct gyro transitions to estimate its matrix")
    gyro_matrix, gyro_rmse, _ = fit_gyroscope(decimated_transitions, gyro_bias)
    write_ros_parameters(
        args.output, accel_bias, accel_matrix, gyro_bias, gyro_matrix
    )

    print(f"Static threshold multiplier: {threshold}")
    print(f"Detected static orientations: {len(intervals)}")
    print(f"Accelerometer magnitude RMSE: {accel_rmse:.4f} m/s^2")
    print(f"Gyro gravity-direction RMSE: {gyro_rmse:.6f}")
    print(f"Initial gyro bias (raw counts): {gyro_bias}")
    print(f"Calibration parameters written to: {args.output}")


def main():
    parser = argparse.ArgumentParser(
        description="Fit the multi-position accelerometer/gyro calibration."
    )
    parser.add_argument("input", type=Path, help="continuous raw CSV from imu_node")
    parser.add_argument(
        "--output", type=Path, default=Path("imu_calibration.yaml")
    )
    parser.add_argument("--initial-seconds", type=float, default=50.0)
    parser.add_argument("--static-window-seconds", type=float, default=2.0)
    parser.add_argument("--minimum-static-seconds", type=float, default=1.0)
    parser.add_argument("--max-threshold-multiplier", type=int, default=20)
    args = parser.parse_args()
    if (
        args.initial_seconds <= 0.0
        or args.static_window_seconds <= 0.0
        or args.minimum_static_seconds <= 0.0
        or args.max_threshold_multiplier < 1
    ):
        parser.error("durations and threshold multiplier must be positive")
    calibrate(args)


if __name__ == "__main__":
    main()
