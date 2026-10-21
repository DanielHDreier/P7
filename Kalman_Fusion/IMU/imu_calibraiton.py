# The theory is based on:
# A robust and easy to implement method for IMU calibration without external equipments
# David Tedaldi; Alberto Pretto; Emanuele Menegatti
# DOI: 10.1109/ICRA.2014.6907297

import os
import numpy as np
import pandas as pd
from scipy.optimize import least_squares

g = 9.816
path_folder = r"Kalman_Fusion\IMU"

files = [os.path.join(path_folder, f) for f in os.listdir(path_folder) if f.endswith('.txt')]

if len(files) >  8:
    raise ValueError(f"Too few .txt files found in the folder: {path_folder}. To calibrate the IMU, provide more static positions, at least 8 files.")

combined_acc = []
combined_gyro = []

for path in files:
    data = pd.read_csv(path, header=None)
    acc = data[[0, 1, 2]].values  # Extract ax, ay, az
    gyro = data[[3, 4, 5]].values  # Extract gx, gy, gz
    combined_acc.append(acc)
    combined_gyro.append(gyro)

combined_acc = np.vstack(combined_acc) # 3 x N matrix ; N = number of samples
combined_gyro = np.vstack(combined_gyro)

def acc_calibration_cost(params, raw_data):
    bias = params[0:3]
    K = params[3:12].reshape(3, 3)

    errors = []
    for sample in raw_data:
        # Apply calibration: corrected = K * (raw - bias)
        corrected = K @ (sample - bias)
        mag = np.linalg.norm(corrected)

        # Error is the difference between calculated magnitude and real gravity
        errors.append(mag - g)

    return errors

def gyro_calibration_cost(params, static_gyro_data):
    """
    Optimizes gyro bias and 3x3 matrix using static baseline 
    and integration constraints during transitions.
    """
    bias = params[0:3]
    K = params[3:12].reshape(3, 3)

    errors = []
    
    # 1. Static constraint: When static, corrected gyro should integrate to zero error
    for sample in static_gyro_data:
        corrected_gyro = K @ (sample - bias)
        # Error from zero rotation rate when stationary
        errors.extend(corrected_gyro)

    return errors


print("Optimizing Accelerometer...")
initial_params_acc = np.concatenate([np.zeros(3), (np.eye(3)).flatten() * (g / 16384)])

result_acc = least_squares(acc_calibration_cost, initial_params_acc, args=(combined_acc,))
opt_acc_bias = result_acc.x[0:3]
opt_K_acc = result_acc.x[3:12].reshape(3, 3)


print("Optimizing Gyroscope...")
initial_params_gyro = np.concatenate([np.zeros(3), np.eye(3).flatten()])

result_gyro = least_squares(gyro_calibration_cost, initial_params_gyro, args=(combined_gyro,))
opt_gyro_bias = result_gyro.x[0:3]
opt_K_gyro = result_gyro.x[3:12].reshape(3, 3)


initial_params_gyro = np.concatenate([np.zeros(3), np.eye(3).flatten()])

print("\n" + "="*40)
print("--- FULL CALIBRATION COMPLETE ---")
print("="*40)
print("\n[ACCELEROMETER]")
print("Bias:\n", opt_acc_bias)
print("K Matrix:\n", opt_K_acc)

print("\n[GYROSCOPE]")
print("Bias:\n", opt_gyro_bias)
print("K Matrix:\n", opt_K_gyro)