# Woodland Navigation

## Live mapping and navigation without a saved map

Install the depth-image scan converter if it is not already installed:

```bash
sudo apt install ros-foxy-depthimage-to-laserscan
```

The ZED node publishes its depth image on `/depth/image_rect_raw` and matching
calibration on `/depth/camera_info`. Nav2 obstacle avoidance uses the
depth-derived occupancy grid; the launch also converts depth to `/scan` for
SLAM. `/points` is not used by this mapping pipeline.

## System architecture

```mermaid
flowchart LR
    camera["ZED camera<br/>depth + CameraInfo"]
    camera_tf["Camera-to-base TF"]
    grid_node["Depth occupancy-grid node<br/>project, transform, filter, ray-trace"]
    grid["/depth_occupancy_grid<br/>OccupancyGrid in base_link"]
    costmaps["Nav2 local + global costmaps<br/>static + inflation layers"]
    planner["Nav2 planner<br/>NavFn"]
    controller["RPP controller"]
    base["Arduino base controller"]
    keyboard["drive_keyboard.py<br/>manual mapping mode"]
    ugv["UGV motors"]
    bag["record_drive.sh<br/>records all ROS topics"]

    scan_converter["Depth to LaserScan<br/>SLAM / AMCL only"]
    scan["/scan<br/>not a Nav2 obstacle source"]
    slam["SLAM Toolbox"]
    map["/map + map-to-odom TF"]
    rviz["RViz goals / map"]

    imu["IMU"]
    features["ZED visual features"]
    motion["Motion estimation"]
    fusion["Odometry fusion"]
    odom["/odometry/filtered<br/>+ odom-to-base TF"]

    camera -->|"depth + calibration"| grid_node
    camera_tf --> grid_node
    grid_node --> grid --> costmaps --> planner --> controller
    controller -->|"/cmd_vel"| base --> ugv

    camera -->|"depth"| scan_converter --> scan --> slam
    slam --> map
    map --> rviz
    map -->|"goal/map transforms"| planner
    camera -->|"images"| features --> motion
    imu --> fusion
    motion -->|"visual odometry"| fusion
    fusion --> odom
    odom --> costmaps
    odom --> controller
    keyboard -->|"/cmd_vel (manual)"| base
    camera -.-> bag
    grid -.-> bag
    scan -.-> bag
    odom -.-> bag
    keyboard -.-> bag
```

Nav2 gets obstacles from the depth camera through `/depth_obstacles` and
`/depth_free` (height-filtered point clouds) in an `ObstacleLayer`. The global
costmap runs in the SLAM `map` frame on top of slam_toolbox's `/map`; the local
costmap is a rolling window in `odom`. `/scan` feeds SLAM and AMCL only.

Build and source the workspace. Start online SLAM, Nav2, the ZED/odometry
nodes, depth conversion, and RViz together:

```bash
cd ~/P7/woodland_navigation_ws
colcon build
source install/setup.bash
ros2 pkg prefix woodland_navigation
ros2 launch woodland_navigation online_navigation_rviz.launch.py
```

The prefix command must print
`/home/$USER/P7/woodland_navigation_ws/install`. If it prints
`/home/$USER/P7/install`, source the workspace setup again from the same
terminal; otherwise ROS may use an older installation that does not contain
the complete navigation launch.

The launch now starts the Arduino motor controller as well. Motor output is
disabled by default; after uploading `Arduino/Motor_control.ino`, connect the
Arduino and test with the wheels raised:

```bash
ros2 launch woodland_navigation online_navigation_rviz.launch.py \
  serial_device:=/dev/ttyACM0 enable_motor:=true
```

The controller converts Nav2 `/cmd_vel` messages into the Arduino serial
protocol and stops the motor when commands time out. Use the actual device path
if the Arduino appears as `/dev/ttyACM1` or another port.
The RPP controller is configured not to rotate in place; this base must move
forward or reverse to change its heading. Enable motor output explicitly when
you are ready to test.

No pre-made map is required. SLAM builds a map in `/map` while you drive. In
RViz, select the **Nav2 Goal** tool, then click and drag on the map to choose a
destination and its heading. SLAM starts its map at the
robot's current location; drive slowly at first and send goals only where the
live map has observed a route. This is goal-directed navigation, not
autonomous frontier exploration.

If RViz shows a green waypoint but no path appears, check the launch terminal
for `Robot is out of bounds of the costmap!`. This can happen when the live map
is still small and the robot is on its edge; Nav2 cannot plan from a start pose
outside the map, even though SLAM is publishing `/map`. Cancel any queued
waypoints, enable the motor, and manually map a larger area before requesting
autonomous navigation:

```bash
ros2 launch woodland_navigation online_navigation_rviz.launch.py \
  serial_device:=/dev/ttyACM0 enable_motor:=true
```

In another sourced terminal, use the keyboard driver at low speed to move the
robot into clear space and turn so SLAM observes the surroundings:

```bash
ros2 run woodland_navigation drive_keyboard.py --speed 0.1 --turn-rate 0.3
```

Keep the robot supervised, make sure the area is clear, and use Space to stop
or Q to quit. Once the global costmap no longer reports the robot out of bounds
and RViz shows mapped free space around the robot, use **Nav2 Goal** or start
the queued waypoint navigation.

This launch uses `slam_toolbox` for live mapping and does not start AMCL.
Therefore an RViz panel entry named **Localization** can remain inactive; that
is not the localization method used here. Before sending a waypoint, wait for
the Nav2 lifecycle nodes to become active and verify that SLAM has published a
map and an odometry transform:

```bash
ros2 lifecycle get /planner_server --spin-time 10
ros2 lifecycle get /controller_server --spin-time 10
timeout 10 ros2 topic echo /map
ros2 run tf2_ros tf2_echo odom base_link
```

The first two commands must report `active`. If `/map` has no message or the
TF command cannot find `odom` to `base_link`, Nav2 cannot create a path and
will not publish motor commands. Let the camera and IMU run until those checks
pass, then choose a goal inside the mapped free space.

### Depth occupancy-grid obstacle mapping

The navigation launches start `depth_occupancy_grid.py`, which projects
sampled depth pixels using camera calibration and transforms them into
`base_link`. Points between 0.10 m and 1.8 m above the base are published on
`/depth_obstacles` (mark and clear); ground points below 0.10 m are published
on `/depth_free` (clear only). Nav2's `ObstacleLayer` ray-traces from these, so
obstacles persist in the costmap and are cleared when seen free again. The
8 m robot-centred `/depth_occupancy_grid` is still published for RViz and bag
debugging, but Nav2 does not use it. `/scan` is retained for SLAM and AMCL.

This implementation uses a fixed base-frame height filter rather than
terrain-plane fitting; tune the height limits for the camera mount and test
carefully on uneven ground. For saved-map navigation, start
`sensors.launch.py` separately before `navigation.launch.py`.

### Record and manually drive a mapping run

`mapping.launch.py` starts the sensors, occupancy-grid generator, SLAM, and
Arduino base controller, but not Nav2. In one terminal, start it with motor
output disabled for a sensor-only test:

```bash
ros2 launch woodland_navigation mapping.launch.py
```

For physical keyboard driving, use this command instead and test with the
wheels raised first:

```bash
ros2 launch woodland_navigation mapping.launch.py enable_motor:=true
```

In another terminal, record all topics—including depth, `/scan` for SLAM,
`/depth_occupancy_grid`, odometry, TF, and drive commands:

```bash
ros2 run woodland_navigation record_drive.sh
```

In a third interactive terminal, manually drive using the keyboard:

```bash
ros2 run woodland_navigation drive_keyboard.py --speed 0.1 --turn-rate 0.3
```

Press **Ctrl-C** in the recording terminal to finish the bag. Do not start the
Nav2 launch at the same time as manual keyboard driving; both can publish
`/cmd_vel`.

The odometry filter publishes `/odometry/filtered`, and the Nav2 controller
must subscribe to that same topic. Verify after launch with
`ros2 node info /controller_server`; its Subscribers list should include
`/odometry/filtered`. If it instead shows `/odom`, rebuild and relaunch so the
controller uses the topic configured in `config/nav2_params.yaml`.

You can also send a goal from another sourced terminal. Coordinates are in the
`map` frame used by live SLAM:

```bash
ros2 run woodland_navigation navigate_to_pose.py 2.0 1.0 --yaw 1.57
```

For an odometry-only setup without a `map -> odom` transform, use
`--frame odom` instead. The command waits for Nav2, reports the goal result, and
returns a non-zero error if the goal is rejected or cannot be reached.

If Nav2 rejects a goal, check its lifecycle state:

```bash
ros2 lifecycle get /bt_navigator
```

It must report `active`. If it is not active, restart the launch and inspect
the Nav2 terminal output for the first lifecycle or parameter error.

To optionally save the map for later use:

```bash
mkdir -p ~/maps
ros2 run nav2_map_server map_saver_cli -f ~/maps/woodland
```

This creates `~/maps/woodland.yaml` and its image file. Saving is optional
for live mapping. For later localization against that saved map, start the
sensors and then Nav2 with:

```bash
ros2 launch woodland_navigation sensors.launch.py
```

```bash
ros2 launch woodland_navigation navigation_rviz.launch.py map:=/home/$USER/maps/woodland.yaml
```

The launch defaults the camera translation to zero and assumes the camera
points forward. Set `camera_x`, `camera_y`, and `camera_z` to the camera's
measured position relative to `base_link` if needed. The map quality depends
on the visual odometry and the camera-to-robot transform being accurate.
Nav2 movement also requires a working base velocity controller.

## Odometry filtering

The sensor launch runs a 3D error-state Kalman filter (`eskf_fusion_node`, node
name `kalman_fusion_node`) by default. Its nominal state is position,
velocity, orientation quaternion, accelerometer bias and gyro bias, with a
15-dimensional error state.

- **Prediction:** every calibrated IMU sample on `/imu/data_raw`, using both
  the accelerometer and the gyroscope.
- **Correction:** each `/visual_odom/increment` message, which gives the
  base_link velocity and the rotation since the previous camera frame. The
  rotation update uses a cloned orientation.
- **At rest:** zero-velocity and zero-rate updates are applied, which keeps
  the gyro bias estimate current.

Filtered odometry is published on `/odometry/filtered` together with the
`odom -> base_link` TF. Both stay planar (x, y, yaw), because Nav2, SLAM Toolbox
and the depth height filter assume a level base. Set `publish_3d: true` in
`config/eskf.yaml` to publish z, roll and pitch as well. Noise densities,
gates and stationary thresholds are all set in `config/eskf.yaml`.

Keep the robot still for about one second after launch. The filter takes roll,
pitch and the initial gyro bias from that stationary interval and logs
`ESKF initialised` when it is ready. Until then it publishes no odometry.

The older planar filters remain available for comparison with
`filter_type:=ekf`, `planar_eskf` or `inekf` (`ikf` is an alias for `inekf`).
Their visual velocity variance, innovation gate, speed limit, stationary
thresholds and gyro-bias calibration can be tuned through the corresponding
`sensors.launch.py` arguments. The planar filters do not estimate roll, pitch,
vertical motion or accelerometer bias.

Motion diagnostics are enabled by default and print throttled one-second
summaries for the calibrated IMU, visual odometry, and Kalman fusion output.
Disable them with `debug_motion:=false` when running without a comparison
console:

```bash
ros2 launch woodland_navigation online_navigation_rviz.launch.py \
  debug_motion:=false
```

## ROS message contracts

The custom interfaces are defined centrally in `src/msg/`:

| Topic | Message | Producer | Consumer |
|---|---|---|---|
| `/feature` | `woodland_navigation/msg/FeatureKeypoints` | ZED feature publisher | Motion estimation |
| `/visual_odom/increment` | `woodland_navigation/msg/VisualOdometryIncrement` | Motion estimation | ESKF fusion |
| `/visual_odom` | `nav_msgs/msg/Odometry` | Motion estimation | Planar filters, RViz/bags |

Motion estimation refines each PnP result and converts it from the camera to
base_link using the `camera_*` launch arguments, the same values that feed the
`base_to_zed` static transform. `/visual_odom/increment` carries the
frame-to-frame body velocity and rotation. `/visual_odom` carries the
accumulated 3D visual pose `C_k = C_{k-1} T_k` and the same velocity.

The custom interfaces are generated by the package-level
`CMakeLists.txt`. Standard sensor and odometry messages are used for the IMU,
motion-estimation, and filter outputs.

## Calibrating the IMU

Run the calibration launch on the robot with the IMU connected:

```bash
ros2 launch woodland_navigation calibrate_imu.launch.py
```

The interactive prompts open in a separate terminal window. Enter `n` and
press Enter in that calibration window, not in the terminal running
`ros2 launch`.

Keep the IMU still for the initial 50 seconds, then follow the prompts to hold
it in 36 clearly different orientations for four seconds each. Rotate around
all three axes and avoid bumps or vibration. When collection finishes, the
launch fits the accelerometer and gyro calibration and writes the parameters
to `config/imu_calibration.yaml` in the installed package share. The normal
`sensors.launch.py` uses that file automatically. Override `calibration_file`
to save the result elsewhere; use the same path for
`sensors.launch.py imu_calibration_file:=...`.

The raw CSV is saved under `~/.ros/woodland_navigation/imu_calibration.csv`;
override `recording_file` to change it. The fitter selects static intervals,
fits the accelerometer matrix, estimates the initial three-axis gyro bias, and
fits the gyro matrix from rotations between static orientations.

The calibration launch disables user-local Python packages for the fitter so
the system NumPy and SciPy versions remain compatible.

## Manual driving over SSH

Build and source the workspace on the robot. Keep the sensor launch running in
one SSH terminal:

```bash
cd ~/P7/woodland_navigation_ws
source /opt/ros/foxy/setup.bash
source install/setup.bash
ros2 launch woodland_navigation sensors.launch.py
```

In another terminal, launch the base controller. Motor output is disabled by
default; deliberately enable it only after checking the robot and raising its
wheels for the first test:

```bash
source /opt/ros/foxy/setup.bash
source ~/P7/woodland_navigation_ws/install/setup.bash
ros2 launch woodland_navigation base_controller.launch.py enable_motor:=true
```

In a third interactive SSH terminal, run the keyboard driver:

```bash
source /opt/ros/foxy/setup.bash
source ~/P7/woodland_navigation_ws/install/setup.bash
ros2 run woodland_navigation drive_keyboard.py
```

Use **W/S** to drive forward/reverse and hold **A/D** to smoothly steer left or
right while stopped. The steering moves progressively toward its limit instead
of jumping to a fixed angle, then smoothly returns to center one second after
A/D input stops. While moving, A/D steers as before. Space stops and centers
the steering, and Q quits. If key presses stop, forward/reverse motion stops
after the shorter drive deadman interval. Use `--speed`, `--turn-rate`,
`--steering-rate-deg-s`, `--steering-deadman`, and `--deadman` to adjust the
defaults. Run it in the SSH terminal itself, not as a background process, so
its keyboard input and stop-on-exit behavior work.

## Record a drive and replay it

The ZED node publishes depth on `/depth/image_rect_raw`, calibration on
`/depth/camera_info`, and extracted features on `/feature`. The grayscale
camera image and IMU temperature are not published because this pipeline has
no consumers for them. Record the active ROS topics (including IMU and motion
commands) from another sourced terminal:

```bash
ros2 run woodland_navigation record_drive.sh
```

By default, the bag is saved under `~/rosbags/drive_<timestamp>`. Pass a
different output directory as the first argument if needed:

```bash
ros2 run woodland_navigation record_drive.sh /media/usb/rosbags
```

Press **Ctrl-C** to finish recording. Copy the completed bag to the test
computer, source the same ROS workspace, then replay it; `ros2 bag play`
republishes the recorded topics, including the camera topics, under their
original names:

```bash
ros2 bag play /path/to/drive_<timestamp>
```
cd /home/xavier/P7/woodland_navigation_ws
source install/setup.bash
ros2 launch woodland_navigation online_navigation_rviz.launch.py \
  serial_device:=/dev/ttyACM0 enable_motor:=true