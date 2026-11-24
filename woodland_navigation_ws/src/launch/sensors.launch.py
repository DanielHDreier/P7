from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    package_share = FindPackageShare("woodland_navigation")
    imu_calibration_file = LaunchConfiguration("imu_calibration_file")
    filter_type = LaunchConfiguration("filter_type")
    visual_velocity_variance = LaunchConfiguration("visual_velocity_variance")
    innovation_gate = LaunchConfiguration("innovation_gate")
    max_visual_speed = LaunchConfiguration("max_visual_speed")
    gyro_bias_z = LaunchConfiguration("gyro_bias_z")
    stationary_speed_threshold = LaunchConfiguration("stationary_speed_threshold")
    stationary_gyro_threshold = LaunchConfiguration("stationary_gyro_threshold")
    auto_calibrate_gyro_bias = LaunchConfiguration("auto_calibrate_gyro_bias")
    debug_motion = LaunchConfiguration("debug_motion")
    forward_sign = LaunchConfiguration("forward_sign")
    lateral_sign = LaunchConfiguration("lateral_sign")
    camera_x = LaunchConfiguration("camera_x")
    camera_y = LaunchConfiguration("camera_y")
    camera_z = LaunchConfiguration("camera_z")
    camera_yaw = LaunchConfiguration("camera_yaw")
    camera_pitch = LaunchConfiguration("camera_pitch")
    camera_roll = LaunchConfiguration("camera_roll")

    return LaunchDescription([
        DeclareLaunchArgument(
            "imu_calibration_file",
            default_value=PathJoinSubstitution(
                [package_share, "config", "imu_calibration.yaml"]
            ),
            description="ROS parameter file with accelerometer and gyro calibration",
        ),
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
        DeclareLaunchArgument(
            "filter_type",
            default_value="ekf",
            description="Planar odometry filter: ekf, eskf, inekf, or ikf",
        ),
        DeclareLaunchArgument("visual_velocity_variance", default_value="0.03"),
        DeclareLaunchArgument("innovation_gate", default_value="9.21"),
        DeclareLaunchArgument("max_visual_speed", default_value="0.75"),
        DeclareLaunchArgument("gyro_bias_z", default_value="0.0"),
        DeclareLaunchArgument("stationary_speed_threshold", default_value="0.05"),
        DeclareLaunchArgument("stationary_gyro_threshold", default_value="0.06"),
        DeclareLaunchArgument("auto_calibrate_gyro_bias", default_value="false"),
        DeclareLaunchArgument(
            "debug_motion",
            default_value="true",
            description="Print throttled IMU, visual odometry, and fusion diagnostics",
        ),
        DeclareLaunchArgument("camera_x", default_value="0.0"),
        DeclareLaunchArgument("camera_y", default_value="0.0"),
        DeclareLaunchArgument("camera_z", default_value="0.0"),
        DeclareLaunchArgument("camera_yaw", default_value="-1.57079632679"),
        DeclareLaunchArgument("camera_pitch", default_value="0.0"),
        DeclareLaunchArgument("camera_roll", default_value="-1.57079632679"),
        Node(
            package="woodland_navigation",
            executable="imu_node",
            name="imu_node",
            output="screen",
            parameters=[imu_calibration_file, {"debug_motion": debug_motion}],
        ),
        Node(
            package="woodland_navigation",
            executable="zed_sdk",
            name="feature_publisher",
            output="screen",
            # Restart if the camera fails to open or drops off USB.
            respawn=True,
            respawn_delay=3.0,
        ),
        Node(
            package="woodland_navigation",
            executable="motion_estimation_node",
            name="motion_estimation",
            output="screen",
            parameters=[{
                "forward_sign": forward_sign,
                "lateral_sign": lateral_sign,
                "debug_motion": debug_motion,
            }],
        ),
        Node(
            package="woodland_navigation",
            executable="kalman_fusion_node",
            name="kalman_fusion_node",
            output="screen",
            parameters=[{
                "filter_type": filter_type,
                "visual_velocity_variance": visual_velocity_variance,
                "innovation_gate": innovation_gate,
                "max_visual_speed": max_visual_speed,
                "gyro_bias_z": gyro_bias_z,
                "stationary_speed_threshold": stationary_speed_threshold,
                "stationary_gyro_threshold": stationary_gyro_threshold,
                "auto_calibrate_gyro_bias": auto_calibrate_gyro_bias,
                # Accelerometer integration drifted to -0.2 m/s while standing
                # still, which made RPP cap its speed command at ~0.05 m/s.
                "use_imu_acceleration": False,
                "debug_motion": debug_motion,
            }],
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
            arguments=[camera_x, camera_y, camera_z,
                       camera_yaw, camera_pitch, camera_roll,
                       "base_link", "zed_left_camera_optical_frame"],
        ),
        Node(
            package="tf2_ros",
            executable="static_transform_publisher",
            name="base_to_zed_depth_scan",
            arguments=[camera_x, camera_y, camera_z,
                       "0", "0", "0",
                       "base_link", "zed_depth_scan_frame"],
        ),
    ])
