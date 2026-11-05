# Woodland Navigation

## Live mapping and navigation without a saved map

Install the depth-image scan converter if it is not already installed:

```bash
sudo apt install ros-foxy-depthimage-to-laserscan
```

The ZED node publishes its depth image on `/depth/image_rect_raw` and matching
calibration on `/depth/camera_info`. The launch converts those to `/scan` for
SLAM and Nav2; `/points` is not used by this mapping pipeline.

Build and source the workspace. Start online SLAM, Nav2, the ZED/odometry
nodes, depth conversion, and RViz together:

```bash
cd ~/P7/woodland_navigation_ws
colcon build
source install/setup.bash
ros2 launch woodland_navigation online_navigation_rviz.launch.py
```

No pre-made map is required. SLAM builds a map in `/map` while you drive. In
RViz, use **2D Goal Pose** to choose destinations. SLAM starts its map at the
robot's current location; drive slowly at first and send goals only where the
live map has observed a route. This is goal-directed navigation, not
autonomous frontier exploration.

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

## Choosing the odometry filter

The sensor launch publishes filtered odometry on `/odometry/filtered`. Choose
the planar filter implementation with `filter_type`:

```bash
ros2 launch woodland_navigation sensors.launch.py filter_type:=ekf
ros2 launch woodland_navigation sensors.launch.py filter_type:=eskf
ros2 launch woodland_navigation sensors.launch.py filter_type:=inekf
```

`filter_type:=ikf` is also accepted as an alias for `inekf`.

All three modes consume `/visual_odom` body-frame linear velocity and the
`/imu/data_raw` yaw rate. The default visual-velocity variance is `0.03`; set
`visual_velocity_variance`, `innovation_gate`, `max_visual_speed`, or
`gyro_bias_z` as launch arguments when sensor characterization supports
different values. A nine-frame median filter feeds the estimator; when the
filtered speed and yaw rate stay below `stationary_speed_threshold` and
`stationary_gyro_threshold`, a zero-velocity update suppresses stationary
drift. Lower the speed threshold if the robot must estimate very slow motion.
While stationary, the node also calibrates the yaw gyro bias from a rolling
IMU window by default; disable `auto_calibrate_gyro_bias` to retain the
configured `gyro_bias_z` value.
For example:

```bash
ros2 launch woodland_navigation sensors.launch.py \
  filter_type:=eskf visual_velocity_variance:=0.02 gyro_bias_z:=0.03
```

These filters are planar and do not estimate roll, pitch, vertical motion, or
accelerometer bias.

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

Use **W/S** to drive forward/reverse, **A/D** to steer left/right, **Space** to
stop, and **Q** to quit. The driver stops automatically if it stops receiving
key presses. Use `--speed`, `--turn-rate`, and `--deadman` to adjust its
conservative defaults. Run it in the SSH terminal itself, not as a background
process, so its keyboard input and stop-on-exit behavior work.

## Record a drive and replay it

The ZED node publishes the grayscale left image on `/camera/image_raw`, depth
on `/depth/image_rect_raw`, calibration on `/depth/camera_info`, and extracted
features on `/feature`. Record every ROS topic (including IMU and motion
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
