from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    package_share = FindPackageShare("woodland_navigation")
    slam_share = FindPackageShare("slam_toolbox")

    camera_arguments = {
        name: LaunchConfiguration(name)
        for name in (
            "camera_x",
            "camera_y",
            "camera_z",
            "camera_yaw",
            "camera_pitch",
            "camera_roll",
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
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                PathJoinSubstitution([package_share, "launch", "sensors.launch.py"])
            ),
            launch_arguments=camera_arguments.items(),
        ),
        Node(
            package="pointcloud_to_laserscan",
            executable="pointcloud_to_laserscan_node",
            name="pointcloud_to_laserscan",
            output="screen",
            remappings=[
                ("cloud_in", "/points"),
                ("scan", "/scan"),
            ],
            parameters=[{
                "target_frame": "base_link",
                "transform_tolerance": 0.1,
                "min_height": 0.10,
                "max_height": 1.5,
                "angle_min": -3.14159265359,
                "angle_max": 3.14159265359,
                "angle_increment": 0.01745329252,
                "scan_time": 0.1,
                "range_min": 0.15,
                "range_max": 20.0,
                "use_inf": True,
            }],
        ),
        Node(
            package="slam_toolbox",
            executable="async_slam_toolbox_node",
            name="slam_toolbox",
            output="screen",
            parameters=[
                PathJoinSubstitution([
                    slam_share,
                    "config",
                    "mapper_params_online_async.yaml",
                ]),
                {
                    "use_sim_time": False,
                    "base_frame": "base_link",
                    "scan_topic": "/scan",
                    "mode": "mapping",
                },
            ],
        ),
    ])
