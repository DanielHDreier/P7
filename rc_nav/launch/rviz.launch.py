"""Open RViz with every rc_nav topic pre-configured.

  ros2 launch rc_nav rviz.launch.py                      # simulation
  ros2 launch rc_nav rviz.launch.py use_sim_time:=false  # real robot
"""
import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    pkg = get_package_share_directory('rc_nav')
    return LaunchDescription([
        DeclareLaunchArgument('use_sim_time', default_value='true'),
        DeclareLaunchArgument('config', default_value=os.path.join(pkg, 'config', 'nav.rviz')),
        Node(package='rviz2', executable='rviz2', name='rviz2', output='screen',
             arguments=['-d', LaunchConfiguration('config')],
             parameters=[{'use_sim_time': LaunchConfiguration('use_sim_time')}]),
    ])
