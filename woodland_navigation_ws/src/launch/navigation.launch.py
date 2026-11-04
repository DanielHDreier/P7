from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    nav2_share = FindPackageShare("nav2_bringup")
    params_file = PathJoinSubstitution([
        FindPackageShare("woodland_navigation"), "config", "nav2_params.yaml"
    ])
    map_file = LaunchConfiguration("map")

    return LaunchDescription([
        DeclareLaunchArgument(
            "map",
            description="Absolute path to a Nav2 YAML occupancy map",
        ),
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                PathJoinSubstitution([nav2_share, "launch", "bringup_launch.py"])
            ),
            launch_arguments={
                "map": map_file,
                "use_sim_time": "false",
                "autostart": "true",
                "params_file": params_file,
            }.items(),
        ),
    ])
