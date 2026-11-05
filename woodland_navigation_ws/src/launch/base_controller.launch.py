from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.parameter_descriptions import ParameterValue
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    enable_motor = LaunchConfiguration("enable_motor")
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
        DeclareLaunchArgument(
            "enable_motor",
            default_value="false",
            description="Enable motor output; test with the wheels raised first",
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
                    "enable_motor": ParameterValue(enable_motor, value_type=bool),
                },
            ],
        ),
    ])
