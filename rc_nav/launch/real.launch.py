"""Real robot: ZED wrapper + URDF + cmd_vel->Ackermann + Nav2.
Needs: ZED SDK + zed-ros2-wrapper (zed_wrapper package) built in your workspace."""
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
    camera_model = LaunchConfiguration('camera_model')

    robot_description = ParameterValue(
        Command(['xacro ', xacro_file, ' use_sim:=false']), value_type=str)

    rsp = Node(package='robot_state_publisher', executable='robot_state_publisher',
               parameters=[{'robot_description': robot_description}])

    # ZED: visual odometry + odom->base_link TF come from here.
    # publish_urdf:=false because our URDF already contains the zed_* frames.
    zed = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(
            get_package_share_directory('zed_wrapper'), 'launch', 'zed_camera.launch.py')),
        launch_arguments={'camera_name': 'zed', 'camera_model': camera_model,
                          'publish_urdf': 'false', 'publish_tf': 'true',
                          'publish_map_tf': 'false'}.items())

    # Nav2 cmd_vel (v, omega) -> steering angle + speed for your motor/servo driver
    ackermann = Node(package='rc_nav', executable='cmd_vel_to_ackermann.py', output='screen',
                     parameters=[{'wheelbase': 0.32, 'max_steer': 0.5, 'max_speed': 1.5}])

    nav = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(pkg, 'launch', 'nav.launch.py')),
        launch_arguments={'use_sim_time': 'false',
                          'odom_topic': '/zed/zed_node/odom'}.items())

    return LaunchDescription([
        DeclareLaunchArgument('camera_model', default_value='zed2i'),
        rsp, zed, ackermann, nav,
    ])
