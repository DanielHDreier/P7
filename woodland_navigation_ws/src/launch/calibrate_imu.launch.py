from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, EmitEvent, RegisterEventHandler
from launch.event_handlers import OnProcessExit
from launch.events import Shutdown
from launch.substitutions import EnvironmentVariable, LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    package_share = FindPackageShare("woodland_navigation")
    calibration_file = LaunchConfiguration("calibration_file")
    recording_file = LaunchConfiguration("recording_file")

    imu_node = Node(
        package="woodland_navigation",
        executable="imu_node",
        name="imu_node",
        output="screen",
        parameters=[{
            "calibration_record": False,
            "calibration_file": recording_file,
        }],
    )
    collector = Node(
        package="woodland_navigation",
        executable="imu_calibration_node",
        name="imu_calibration_client",
        output="screen",
        emulate_tty=True,
        prefix="gnome-terminal --wait --",
    )
    fitter = Node(
        package="woodland_navigation",
        executable="imu_calibration.py",
        name="imu_calibration_fitter",
        arguments=[recording_file, "--output", calibration_file],
        output="screen",
        additional_env={"PYTHONNOUSERSITE": "1"},
    )

    def fit_after_collection(event, _context):
        if event.returncode != 0:
            return [EmitEvent(event=Shutdown(
                reason=f"IMU calibration collection failed with exit code {event.returncode}"
            ))]
        return [fitter]

    def stop_after_fitting(event, _context):
        reason = "IMU calibration complete" if event.returncode == 0 else (
            f"IMU calibration fitting failed with exit code {event.returncode}"
        )
        return [EmitEvent(event=Shutdown(reason=reason))]

    return LaunchDescription([
        DeclareLaunchArgument(
            "calibration_file",
            default_value=PathJoinSubstitution(
                [package_share, "config", "imu_calibration.yaml"]
            ),
            description="ROS parameter file to write and use for future IMU launches",
        ),
        DeclareLaunchArgument(
            "recording_file",
            default_value=PathJoinSubstitution([
                EnvironmentVariable("HOME"),
                ".ros",
                "woodland_navigation",
                "imu_calibration.csv",
            ]),
            description="Raw IMU CSV path used during calibration",
        ),
        RegisterEventHandler(
            OnProcessExit(target_action=collector, on_exit=fit_after_collection)
        ),
        RegisterEventHandler(
            OnProcessExit(target_action=fitter, on_exit=stop_after_fitting)
        ),
        imu_node,
        collector,
    ])
