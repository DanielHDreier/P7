from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    package_share = FindPackageShare("woodland_navigation")
    nav2_share = FindPackageShare("nav2_bringup")
    nav2_params = PathJoinSubstitution([
        package_share, "config", "nav2_params.yaml"
    ])

    camera_arguments = {
        name: LaunchConfiguration(name)
        for name in (
            "camera_x",
            "camera_y",
            "camera_z",
            "camera_yaw",
            "camera_pitch",
            "camera_roll",
            "debug_motion",
        )
    }

    return LaunchDescription([
        DeclareLaunchArgument(
            "camera_x",
            default_value="0.0",
            description="Camera translation from base_link in meters",
        ),
        DeclareLaunchArgument("camera_y", default_value="0.0"),
        DeclareLaunchArgument("camera_z", default_value="0.0"),
        DeclareLaunchArgument("camera_yaw", default_value="-1.57079632679"),
        DeclareLaunchArgument("camera_pitch", default_value="0.0"),
        DeclareLaunchArgument("camera_roll", default_value="-1.57079632679"),
        DeclareLaunchArgument(
            "debug_motion",
            default_value="true",
            description="Print throttled IMU, visual odometry, and fusion diagnostics",
        ),
        DeclareLaunchArgument(
            "serial_device",
            default_value="/dev/ttyACM0",
            description="Arduino motor-controller serial device",
        ),
        DeclareLaunchArgument(
            "enable_motor",
            default_value="false",
            description="Enable motor output; test with the wheels raised first",
        ),
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                PathJoinSubstitution([
                    package_share, "launch", "sensors.launch.py"
                ])
            ),
            launch_arguments=camera_arguments.items(),
        ),
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                PathJoinSubstitution([
                    package_share, "launch", "base_controller.launch.py"
                ])
            ),
            launch_arguments={
                "serial_device": LaunchConfiguration("serial_device"),
                "enable_motor": LaunchConfiguration("enable_motor"),
            }.items(),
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
        Node(
            package="slam_toolbox",
            executable="async_slam_toolbox_node",
            name="slam_toolbox",
            output="screen",
            parameters=[
                PathJoinSubstitution([
                    package_share, "config", "slam_params.yaml"
                ]),
            ],
        ),
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                PathJoinSubstitution([
                    nav2_share, "launch", "navigation_launch.py"
                ])
            ),
            launch_arguments={
                "use_sim_time": "false",
                "autostart": "true",
                "params_file": nav2_params,
                "map_subscribe_transient_local": "true",
            }.items(),
        ),
        Node(
            package="rviz2",
            executable="rviz2",
            name="rviz2",
            output="screen",
            arguments=[
                "-d",
                PathJoinSubstitution([
                    nav2_share, "rviz", "nav2_default_view.rviz"
                ]),
            ],
            parameters=[{"use_sim_time": False}],
        ),
    ])
