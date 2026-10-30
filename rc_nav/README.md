# rc_nav – Nav2 platform for an RC-car robot (ZED camera)

Stack: Gazebo Harmonic + ROS 2 Jazzy + Nav2 (A* global planner, Regulated Pure Pursuit local controller).
Sim and real robot share the same URDF, Nav2 params and topic names.

## Install (Ubuntu 24.04 / Jazzy)
    sudo apt install ros-jazzy-navigation2 ros-jazzy-nav2-bringup ros-jazzy-ros-gz \
                     ros-jazzy-xacro ros-jazzy-ackermann-msgs ros-jazzy-rviz2
    mkdir -p ~/ws/src && cp -r rc_nav ~/ws/src/ && cd ~/ws
    colcon build --symlink-install && source install/setup.bash

## Run in simulation
    ros2 launch rc_nav sim.launch.py
    # RViz: fixed frame = odom. Add: Map (/global_costmap/costmap), Map (/local_costmap/costmap),
    #       Path (/plan), PointCloud2 (/zed/zed_node/point_cloud/cloud_registered), TF, RobotModel
    ros2 run rviz2 rviz2 --ros-args -p use_sim_time:=true
    # send a goal (odom frame), or use RViz "2D Goal Pose" (needs a Nav2 goal tool / publishes /goal_pose):
    ros2 action send_goal /navigate_to_pose nav2_msgs/action/NavigateToPose \
      "{pose: {header: {frame_id: odom}, pose: {position: {x: 8.0, y: 0.0}, orientation: {w: 1.0}}}}"

## Run on the real robot
1. Install ZED SDK, build `zed-ros2-wrapper` in the same workspace.
2. Write a driver node: subscribe `/ackermann_cmd` (ackermann_msgs/AckermannDriveStamped) -> motor + servo.
3. `ros2 launch rc_nav real.launch.py camera_model:=zed2i`
   Check `ros2 run tf2_tools view_frames`: you need ONE tree odom -> base_link -> zed_camera_link -> ...
   Test with the wheels off the ground first!

## Where to change things
| I want to...                        | Edit                                                       |
|-------------------------------------|------------------------------------------------------------|
| car dimensions, steering, ZED mount | urdf/rc_car.urdf.xacro (top properties) + ackermann params in launch/real.launch.py |
| speed / lookahead / regulation      | config/nav2_params.yaml -> controller_server/FollowPath    |
| switch A* -> Hybrid-A* (turn-aware) | config/nav2_params.yaml -> planner_server (commented block) |
| obstacle sensing (height, range)    | nav2_params.yaml -> *_costmap/obstacle_layer               |
| recovery behaviour                  | config/navigate_car.xml                                    |
| test world                          | worlds/obstacles.sdf                                       |
| different controller                | change FollowPath plugin (e.g. MPPI with Ackermann model)  |

## Design choices / limits
* No static map: costmaps are rolling windows in `odom`. Goals must be within ~15 m. For long routes add
  map_server + ZED area-memory (map->odom) or RTAB-Map, then switch costmap global_frame to `map`.
* Nav2 outputs v and omega; the sim plugin and `cmd_vel_to_ackermann.py` turn that into steering.
* NavFn A* ignores minimum turn radius; if the car cuts corners, use the Smac Hybrid block.
* Written against Jazzy + Gazebo Harmonic; untested on hardware. Expect small tweaks.
