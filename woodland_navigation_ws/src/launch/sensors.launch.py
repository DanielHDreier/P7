from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, OpaqueFunction
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def fusion_node(context, *args, **kwargs):
    """Start the 3D ESKF (default) or one of the planar comparison filters."""
    package_share = FindPackageShare("woodland_navigation")
    filter_type = LaunchConfiguration("filter_type").perform(context).strip().lower()
    debug_motion = LaunchConfiguration("debug_motion")
    if filter_type == "eskf":
        return [Node(
            package="woodland_navigation",
            executable="eskf_fusion_node",
            name="kalman_fusion_node",
            output="screen",
            parameters=[
                PathJoinSubstitution([package_share, "config", "eskf.yaml"]),
                {
                    "max_visual_speed": LaunchConfiguration("max_visual_speed"),
                    "stationary_speed_threshold":
                        LaunchConfiguration("stationary_speed_threshold"),
                    "stationary_gyro_threshold":
                        LaunchConfiguration("stationary_gyro_threshold"),
                    "debug_motion": debug_motion,
                },
            ],
        )]

    return [Node(
        package="woodland_navigation",
        executable="kalman_fusion_node",
        name="kalman_fusion_node",
        output="screen",
        parameters=[{
            "filter_type": filter_type,
            "visual_velocity_variance": LaunchConfiguration("visual_velocity_variance"),
            "innovation_gate": LaunchConfiguration("innovation_gate"),
            "max_visual_speed": LaunchConfiguration("max_visual_speed"),
            "gyro_bias_z": LaunchConfiguration("gyro_bias_z"),
            "stationary_speed_threshold": LaunchConfiguration("stationary_speed_threshold"),
            "stationary_gyro_threshold": LaunchConfiguration("stationary_gyro_threshold"),
            "auto_calibrate_gyro_bias": LaunchConfiguration("auto_calibrate_gyro_bias"),
            # Accelerometer integration drifted to -0.2 m/s while standing
            # still, which made RPP cap its speed command at ~0.05 m/s. (The
            # 3D ESKF estimates the accelerometer bias and does use it.)
            "use_imu_acceleration": False,
            "debug_motion": debug_motion,
        }],
    )]


def generate_launch_description():
    package_share = FindPackageShare("woodland_navigation")
    imu_calibration_file = LaunchConfiguration("imu_calibration_file")
    debug_motion = LaunchConfiguration("debug_motion")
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
            "filter_type",
            default_value="eskf",
            description="Odometry filter: eskf (3D 15-state ESKF, config/eskf.yaml) "
                        "or the planar comparison filters ekf, planar_eskf, inekf, ikf",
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
                # Same mounting as the base_to_zed static transform below.
                "camera_x": camera_x,
                "camera_y": camera_y,
                "camera_z": camera_z,
                "camera_yaw": camera_yaw,
                "camera_pitch": camera_pitch,
                "camera_roll": camera_roll,
                "debug_motion": debug_motion,
            }],
        ),
        OpaqueFunction(function=fusion_node),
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
