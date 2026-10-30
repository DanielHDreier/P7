"""Gazebo (Harmonic) + robot + bridge + Nav2."""
import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import Command, LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue


def generate_launch_description():
    pkg = get_package_share_directory('rc_nav')
    xacro_file = os.path.join(pkg, 'urdf', 'rc_car.urdf.xacro')
    default_world = os.path.join(pkg, 'worlds', 'forest_biome_navigation.sdf')
    world = LaunchConfiguration('world')

    robot_description = ParameterValue(
        Command(['xacro ', xacro_file, ' use_sim:=true']), value_type=str)

    gz = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(
            get_package_share_directory('ros_gz_sim'), 'launch', 'gz_sim.launch.py')),
        launch_arguments={'gz_args': ['-r ', world]}.items())

    rsp = Node(package='robot_state_publisher', executable='robot_state_publisher',
               parameters=[{'robot_description': robot_description, 'use_sim_time': True}])

    spawn = Node(package='ros_gz_sim', executable='create', output='screen',
                 arguments=['-topic', 'robot_description', '-name', 'rc_car', '-z', '0.1'])

    bridge = Node(package='ros_gz_bridge', executable='parameter_bridge', output='screen',
                  parameters=[{'config_file': os.path.join(pkg, 'config', 'bridge.yaml'),
                               'use_sim_time': True}])

    arguments=['-topic', 'robot_description', '-name', 'rc_car',
              '-x', '0', '-y', '-18', '-z', '0.0', '-Y', '1.5708']

    nav = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(pkg, 'launch', 'nav.launch.py')),
        launch_arguments={'use_sim_time': 'true'}.items())

    return LaunchDescription([
        DeclareLaunchArgument('world', default_value=default_world),
        gz, rsp, spawn, bridge, nav,
    ])
