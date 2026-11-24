"""View-only RViz for a remote PC (no Nav2 needed on the PC).

Uses the same layout as online_navigation_rviz.launch.py (a copy of Nav2's
nav2_default_view.rviz, with map/costmap subscriptions set to Volatile so it
also works when replaying a rosbag). Send goals with nav_terminal.py on the robot.

Replaying a bag: start this first, then `ros2 bag play <bag_dir>`.

Works without building, straight from the source tree:
    ros2 launch <repo>/woodland_navigation_ws/src/launch/remote_rviz.launch.py
or skip launch entirely:
    rviz2 -d <repo>/woodland_navigation_ws/src/rviz/woodland_view.rviz

The PC and robot need the same ROS_DOMAIN_ID and the same network.
"""

import os

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node

HERE = os.path.dirname(os.path.realpath(__file__))
# Source tree: src/launch -> src/rviz.  Installed: share/<pkg>/launch -> share/<pkg>/rviz
DEFAULT_RVIZ = os.path.join(HERE, "..", "rviz", "woodland_view.rviz")


def generate_launch_description():
    return LaunchDescription([
        DeclareLaunchArgument(
            "rviz_config",
            default_value=os.path.normpath(DEFAULT_RVIZ),
            description="RViz config file to load",
        ),
        Node(
            package="rviz2",
            executable="rviz2",
            name="rviz2",
            output="screen",
            arguments=["-d", LaunchConfiguration("rviz_config")],
        ),
    ])
