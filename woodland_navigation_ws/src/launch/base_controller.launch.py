from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    params_file = PathJoinSubstitution([
        FindPackageShare("woodland_navigation"),
        "config",
        "base_controller.yaml",
    ])

    return LaunchDescription([
        DeclareLaunchArgument(
            "serial_device",
            default_value="/dev/ttyACM0",
            description="Arduino serial device",
        ),
        Node(
            package="woodland_navigation",
            executable="arduino_base_controller",
            name="arduino_base_controller",
            output="screen",
            parameters=[
                params_file,
                {
                    "serial_device": LaunchConfiguration("serial_device"),
                },
            ],
        ),
    ])
