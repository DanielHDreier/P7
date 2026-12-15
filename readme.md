# P7 – Woodland Navigation

A ROS 2 (Foxy) navigation stack for a small Ackermann-steered ground vehicle (UGV) that maps and drives through woodland terrain. The robot uses a ZED stereo camera and an IMU for odometry, builds a map live with SLAM Toolbox, and drives to goals with Nav2. An Arduino controls the drive motor and steering servo.

No map is needed beforehand: the robot maps as it drives, and you send goals inside the area it has already mapped.

> For complete step-by-step operating instructions and troubleshooting, see the
> **[detailed guide](woodland_navigation_ws/src/README.md)**.

---

## Features

- **Visual-inertial odometry**: SIFT features from the ZED camera (GPU-accelerated with PopSift), frame-to-frame PnP motion estimation, and fusion with the IMU in a 3D error-state Kalman filter (ESKF).
- **Live SLAM**: `slam_toolbox` builds `/map` from a laser scan derived from the depth image.
- **Depth-based obstacle detection**: depth pixels are projected into `base_link`, height-filtered, and fed to Nav2's `ObstacleLayer` as obstacle/free-space point clouds.
- **Nav2 for car-like steering**: a Regulated Pure Pursuit controller and a custom behaviour tree (`navigate_ackermann.xml`). The robot never rotates in place.
- **Arduino base controller**: turns `/cmd_vel` into PWM and servo commands over serial, with timeouts on both the PC and Arduino side.
- **Tooling**: IMU calibration, keyboard teleop, rosbag recording, a terminal goal sender (no RViz needed), and remote RViz from a PC.

## Hardware

| Component | Role |
|---|---|
| NVIDIA Jetson (CUDA) | Main computer running ROS 2 Foxy |
| ZED stereo camera + ZED SDK | Depth images, camera intrinsics, and image features |
| I²C IMU (default `/dev/i2c-8`, address `0x69`) | Accelerometer and gyro at 400 Hz |
| Arduino with H-bridge motor driver + steering servo | Drive motor (pins 5/6/7/8) and steering (pin 3) |

## System overview

```mermaid
flowchart LR
    zed["ZED camera"] -->|features| vo["Motion estimation<br/>(PnP)"]
    imu["IMU"] --> eskf["ESKF fusion"]
    vo -->|/visual_odom/increment| eskf
    eskf -->|/odometry/filtered + odom→base_link| nav2

    zed -->|depth| grid["depth_occupancy_grid.py"]
    grid -->|/depth_obstacles, /depth_free| nav2["Nav2<br/>NavFn + RPP"]
    zed -->|depth| scan["depthimage_to_laserscan"] -->|/scan| slam["SLAM Toolbox"]
    slam -->|/map| nav2

    nav2 -->|/cmd_vel| base["arduino_base_controller"] -->|serial| ard["Arduino<br/>motor + servo"]
    keys["drive_keyboard.py"] -->|/cmd_vel| base
```

## Repository layout

```
P7/
├── Arduino/
│   └── Motor_control.ino          # Motor + steering firmware (serial protocol)
└── woodland_navigation_ws/        # colcon workspace
    ├── build.sh                   # Clean build helper
    └── src/                       # ROS 2 package: woodland_navigation
        ├── config/                # Nav2, SLAM, ESKF/EKF, IMU calibration, BT XML
        ├── launch/                # Launch files (see below)
        ├── modules/
        │   ├── feature_extraction/   # ZED SDK + PopSift feature publisher (zed_sdk)
        │   ├── motion_estimation/    # PnP visual odometry
        │   ├── kalman_Fusion/        # ESKF library + node, legacy planar filters
        │   ├── imu/                  # IMU driver and calibration tools
        │   └── navigation/           # Arduino base controller
        ├── msg/                   # FeatureKeypoints, VisualOdometryIncrement
        ├── scripts/               # Python/shell tools (teleop, goals, grids, recording)
        ├── rviz/                  # RViz configurations
        └── test/                  # ESKF unit tests (gtest)
```

## Dependencies

- Ubuntu 20.04 with **ROS 2 Foxy** (`/opt/ros/foxy`)
- ROS packages: `nav2_bringup`, `slam_toolbox`, `depthimage_to_laserscan`, `robot_localization`, `nav2_msgs`, `tf2_ros`
- **ZED SDK** (`/usr/local/zed`), **CUDA**, and **PopSift**: needed to build the `zed_sdk` feature node
- **OpenCV**, **Eigen3**
- `libi2c-dev`: needed to build `imu_node` and `imu_calibration_node`
- Python: `numpy`, `scipy`

```bash
sudo apt install ros-foxy-navigation2 ros-foxy-nav2-bringup ros-foxy-slam-toolbox \
                 ros-foxy-depthimage-to-laserscan ros-foxy-robot-localization \
                 libi2c-dev libeigen3-dev
```

If the ZED, CUDA, PopSift, or I²C dependencies are missing, CMake prints a warning and skips those nodes. Everything else still builds.

## Build

```bash
git clone https://github.com/DanielHDreier/P7.git ~/P7
cd ~/P7/woodland_navigation_ws
source /opt/ros/foxy/setup.bash
colcon build            # or: ./build.sh  (clean CMake cache build)
source install/setup.bash
```

Check that ROS is using this workspace:

```bash
ros2 pkg prefix woodland_navigation   # should print …/P7/woodland_navigation_ws/install
```

Run the unit tests:

```bash
colcon test --packages-select woodland_navigation && colcon test-result --verbose
```

## Arduino firmware

Upload `Arduino/Motor_control.ino` with the Arduino IDE. It reads one command per line at **115200 baud**:

```
M,<pwm>,<angle>\n
  pwm   : -255..255   (positive = forward)
  angle : 0..180      (servo angle, 90 = centre)
```

If no valid command arrives for 500 ms, the motor stops.

## Quick start

> ⚠️ **Safety:** the base controller sends motor commands as soon as it connects to the Arduino. Test with the wheels off the ground first, keep the robot supervised, and keep the area clear.

**1. Calibrate the IMU** (once, or after remounting it):

```bash
ros2 launch woodland_navigation calibrate_imu.launch.py
```

**2. Start live mapping and navigation** (sensors, ESKF, SLAM, Nav2, base controller, RViz):

```bash
ros2 launch woodland_navigation online_navigation_rviz.launch.py serial_device:=/dev/ttyACM0
```

Keep the robot still for about 1 s after launch, until the ESKF logs `ESKF initialised`.

**3. Send a goal**: in RViz, use **Nav2 Goal**, or from a terminal:

```bash
ros2 run woodland_navigation navigate_to_pose.py 2.0 1.0 --yaw 1.57
# or the interactive terminal client (no RViz needed):
ros2 run woodland_navigation nav_terminal.py
```

Only send goals inside space the map has already seen. If Nav2 reports `Robot is out of bounds of the costmap!`, drive manually first to grow the map.

### Manual driving and recording

```bash
ros2 launch woodland_navigation mapping.launch.py                            # sensors + SLAM, no Nav2
ros2 run woodland_navigation drive_keyboard.py --speed 0.1 --turn-rate 0.3   # W/S drive, A/D steer, Space stop, Q quit
ros2 run woodland_navigation record_drive.sh                                 # bag → ~/rosbags/drive_<timestamp>
```

Don't run Nav2 and keyboard teleop at the same time, because both publish `/cmd_vel`.

## Launch files

| Launch file | What it starts |
|---|---|
| `online_navigation_rviz.launch.py` | Full stack: sensors, odometry, SLAM, depth obstacles, Nav2, base controller, RViz |
| `mapping.launch.py` | Sensors, SLAM, and base controller, without Nav2 (for manual mapping runs) |
| `sensors.launch.py` | IMU, ZED features, motion estimation, Kalman fusion, static TFs |
| `navigation.launch.py` | Nav2 with depth obstacles (start `sensors.launch.py` first) |
| `base_controller.launch.py` | Arduino base controller only |
| `calibrate_imu.launch.py` | Interactive IMU calibration |
| `remote_rviz.launch.py` | RViz on a PC on the same network / `ROS_DOMAIN_ID` |

Useful arguments:

| Argument | Default | Description |
|---|---|---|
| `serial_device` | `/dev/ttyACM0` | Arduino serial port |
| `camera_x/y/z`, `camera_yaw/pitch/roll` | `0`, `-π/2, 0, -π/2` | Camera pose relative to `base_link` |
| `map_source` | `slam` | `slam`, or `odom_grid` to build `/map` from the depth grids |
| `slam_correction` | `false` | Let SLAM scan matching correct the pose (otherwise `map→odom` = identity) |
| `use_rviz` | `true` | Set `false` when using `remote_rviz.launch.py` on a PC |
| `debug_motion` | `true` | Print IMU / VO / fusion diagnostics |
| `filter_type` | `eskf` | `eskf`, or the older planar filters `ekf`, `planar_eskf`, `inekf` |

## Key topics

| Topic | Type | Description |
|---|---|---|
| `/feature` | `woodland_navigation/FeatureKeypoints` | Keypoints, 3D points, and descriptors from the ZED |
| `/visual_odom/increment` | `woodland_navigation/VisualOdometryIncrement` | Frame-to-frame body velocity and rotation |
| `/visual_odom` | `nav_msgs/Odometry` | Accumulated visual pose |
| `/imu/data_raw` | `sensor_msgs/Imu` | Calibrated IMU samples |
| `/odometry/filtered` | `nav_msgs/Odometry` | Fused odometry (+ `odom→base_link` TF) |
| `/depth_obstacles`, `/depth_free` | `sensor_msgs/PointCloud2` | Height-filtered obstacle / free points for Nav2 |
| `/depth_occupancy_grid` | `nav_msgs/OccupancyGrid` | 8 m robot-centred grid (visualisation / debugging) |
| `/scan` | `sensor_msgs/LaserScan` | Depth-derived scan for SLAM |
| `/map` | `nav_msgs/OccupancyGrid` | Live SLAM map |
| `/cmd_vel` | `geometry_msgs/Twist` | Velocity commands to the base controller |

## Configuration

All tuning is in `woodland_navigation_ws/src/config/`:

- `nav2_params.yaml`: costmaps, planner, RPP controller
- `navigate_ackermann.xml`: Nav2 behaviour tree for car-like steering
- `slam_params.yaml`: SLAM Toolbox
- `eskf.yaml`: ESKF noise densities, gates, stationary thresholds, `publish_3d`
- `ekf.yaml`: legacy planar filter
- `imu_calibration.yaml`: generated by the calibration launch
- `base_controller.yaml`: wheelbase (0.49 m), PWM limits, servo range, and command timeout
