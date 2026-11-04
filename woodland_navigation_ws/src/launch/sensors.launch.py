from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    package_share = FindPackageShare("woodland_navigation")
    ekf_config = PathJoinSubstitution([package_share, "config", "ekf.yaml"])
    forward_sign = LaunchConfiguration("forward_sign")
    lateral_sign = LaunchConfiguration("lateral_sign")

    return LaunchDescription([
        DeclareLaunchArgument(
            "forward_sign",
            default_value="-1.0",
            description="Sign converting ZED optical-frame Z motion to base forward motion",
        ),
        DeclareLaunchArgument(
            "lateral_sign",
            default_value="1.0",
            description="Sign converting ZED optical-frame X motion to base left motion",
        ),
        Node(
            package="woodland_navigation",
            executable="imu_node",
            name="imu_node",
            output="screen",
        ),
        Node(
            package="woodland_navigation",
            executable="zed_sdk",
            name="feature_publisher",
            output="screen",
        ),
        Node(
            package="woodland_navigation",
            executable="motion_estimation_node",
            name="motion_estimation",
            output="screen",
        ),
        Node(
            package="woodland_navigation",
            executable="visual_odom_adapter",
            name="visual_odom_adapter",
            output="screen",
            parameters=[{
                "forward_sign": forward_sign,
                "lateral_sign": lateral_sign,
            }],
        ),
        Node(
            package="robot_localization",
            executable="ekf_node",
            name="ekf_filter_node",
            output="screen",
            parameters=[ekf_config],
            remappings=[("odometry/filtered", "/odometry/filtered")],
        ),
        Node(
            package="tf2_ros",
            executable="static_transform_publisher",
            name="base_to_imu",
            arguments=["0", "0", "0", "0", "0", "0", "base_link", "imu_link"],
        ),
        Node(
            package="tf2_ros",
            executable="static_transform_publisher",
            name="base_to_zed",
            arguments=["0", "0", "0", "0", "0", "0",
                       "base_link", "zed_left_camera_optical_frame"],
        ),
    ])
