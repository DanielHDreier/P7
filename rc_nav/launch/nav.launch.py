"""Nav2 servers: A* planner + Regulated Pure Pursuit. Shared by sim and real."""
import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    pkg = get_package_share_directory('rc_nav')
    params = os.path.join(pkg, 'config', 'nav2_params.yaml')
    bt_xml = os.path.join(pkg, 'config', 'navigate_car.xml')
    use_sim_time = LaunchConfiguration('use_sim_time')
    odom_topic = LaunchConfiguration('odom_topic')
    common = {'use_sim_time': use_sim_time}

    nodes = [
        Node(package='nav2_controller', executable='controller_server', name='controller_server',
             output='screen', parameters=[params, common, {'odom_topic': odom_topic}]),
        Node(package='nav2_planner', executable='planner_server', name='planner_server',
             output='screen', parameters=[params, common]),
        Node(package='nav2_behaviors', executable='behavior_server', name='behavior_server',
             output='screen', parameters=[params, common]),
        Node(package='nav2_bt_navigator', executable='bt_navigator', name='bt_navigator',
             output='screen',
             parameters=[params, common, {'default_nav_to_pose_bt_xml': bt_xml,
                                          'odom_topic': odom_topic}]),
        Node(package='nav2_lifecycle_manager', executable='lifecycle_manager',
             name='lifecycle_manager_navigation', output='screen',
             parameters=[common, {'autostart': True,
                                  'node_names': ['controller_server', 'planner_server',
                                                 'behavior_server', 'bt_navigator']}]),
    ]
    return LaunchDescription([
        DeclareLaunchArgument('use_sim_time', default_value='false'),
        DeclareLaunchArgument('odom_topic', default_value='/odom'),
        *nodes,
    ])
