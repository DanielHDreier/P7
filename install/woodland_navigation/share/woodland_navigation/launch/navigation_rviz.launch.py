from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    nav2_share = FindPackageShare("nav2_bringup")
    package_share = FindPackageShare("woodland_navigation")

    return LaunchDescription([
        DeclareLaunchArgument(
            "map",
            description="Absolute path to a Nav2 YAML occupancy map",
        ),
        DeclareLaunchArgument(
            "rviz_config",
            default_value=PathJoinSubstitution([
                nav2_share, "rviz", "nav2_default_view.rviz"
            ]),
            description="RViz configuration file",
        ),
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                PathJoinSubstitution([
                    package_share, "launch", "navigation.launch.py"
                ])
            ),
            launch_arguments={
                "map": LaunchConfiguration("map"),
            }.items(),
        ),
        Node(
            package="rviz2",
            executable="rviz2",
            name="rviz2",
            output="screen",
            arguments=["-d", LaunchConfiguration("rviz_config")],
            parameters=[{"use_sim_time": False}],
        ),
    ])
