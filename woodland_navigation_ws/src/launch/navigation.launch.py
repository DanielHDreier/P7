from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    nav2_share = FindPackageShare("nav2_bringup")
    package_share = FindPackageShare("woodland_navigation")
    map_file = LaunchConfiguration("map")
    params_file = PathJoinSubstitution([
        package_share, "config", "nav2_params.yaml"
    ])

    return LaunchDescription([
        DeclareLaunchArgument(
            "map",
            description="Absolute path to a Nav2 YAML occupancy map",
        ),
        Node(
            package="depthimage_to_laserscan",
            executable="depthimage_to_laserscan_node",
            name="depthimage_to_laserscan",
            output="screen",
            remappings=[
                ("depth", "/depth/image_rect_raw"),
                ("depth_camera_info", "/depth/camera_info"),
                ("scan", "/scan"),
            ],
            parameters=[{
                "scan_time": 0.033,
                "range_min": 0.45,
                "range_max": 10.0,
                "scan_height": 20,
                "output_frame": "zed_depth_scan_frame",
            }],
        ),
        Node(
            package="woodland_navigation",
            executable="depth_occupancy_grid.py",
            name="depth_occupancy_grid",
            output="screen",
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
