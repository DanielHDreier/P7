from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, TimerAction
from launch.conditions import IfCondition, LaunchConfigurationEquals
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution, PythonExpression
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
        DeclareLaunchArgument(
            "map_source",
            default_value="slam",
            description="slam: slam_toolbox builds /map from /scan. "
                        "odom_grid: odom_occupancy_map.py builds /map from the depth grids",
        ),
        DeclareLaunchArgument(
            "slam_correction",
            default_value="false",
            description="Only with map_source:=slam. false: SLAM only builds the map and "
                        "the pose is purely the Kalman odometry (map -> odom stays identity). "
                        "true: SLAM scan matching / loop closing also corrects the pose",
        ),
        # slam_toolbox 2.4.1 always publishes map -> odom (transform_publish_period
        # 0 is ignored) and, even with scan matching off, it moved the robot by
        # ~1 m over 7 m in the map frame. Without correction it therefore runs on a
        # private TF tree (/slam/tf, fed by tf_relay.py), so its map -> odom never
        # reaches /tf; map -> odom is pinned to identity below.
        Node(
            condition=IfCondition(PythonExpression([
                "'", LaunchConfiguration("map_source"), "' == 'slam' and '",
                LaunchConfiguration("slam_correction"), "'.lower() == 'true'"])),
            package="slam_toolbox",
            executable="async_slam_toolbox_node",
            name="slam_toolbox",
            output="screen",
            parameters=[
                PathJoinSubstitution([package_share, "config", "slam_params.yaml"]),
                {"use_scan_matching": True, "do_loop_closing": True},
            ],
        ),
        Node(
            condition=IfCondition(PythonExpression([
                "'", LaunchConfiguration("map_source"), "' == 'slam' and '",
                LaunchConfiguration("slam_correction"), "'.lower() != 'true'"])),
            package="slam_toolbox",
            executable="async_slam_toolbox_node",
            name="slam_toolbox",
            output="screen",
            parameters=[
                PathJoinSubstitution([package_share, "config", "slam_params.yaml"]),
                # Karto inserts each scan at the odometry pose.
                {"use_scan_matching": False, "do_loop_closing": False},
            ],
            remappings=[("/tf", "/slam/tf"), ("/tf_static", "/slam/tf_static")],
        ),
        Node(
            condition=IfCondition(PythonExpression([
                "'", LaunchConfiguration("map_source"), "' == 'slam' and '",
                LaunchConfiguration("slam_correction"), "'.lower() != 'true'"])),
            package="woodland_navigation",
            executable="tf_relay.py",
            name="slam_tf_relay",
            output="screen",
        ),
        # Pin map -> odom to identity whenever nothing corrects the pose: always
        # with odom_grid, and with slam when slam_correction is false. Nav2, RViz
        # and nav_terminal.py keep working in the map frame.
        Node(
            condition=IfCondition(PythonExpression([
                "'", LaunchConfiguration("map_source"), "' == 'odom_grid' or ('",
                LaunchConfiguration("map_source"), "' == 'slam' and '",
                LaunchConfiguration("slam_correction"), "'.lower() != 'true')"])),
            package="tf2_ros",
            executable="static_transform_publisher",
            name="map_to_odom_identity",
            arguments=["0", "0", "0", "0", "0", "0", "map", "odom"],
        ),
        # odom_grid: build /map from the depth grids placed with the Kalman pose;
        # Nav2's static layer turns it into costs.
        Node(
            condition=LaunchConfigurationEquals("map_source", "odom_grid"),
            package="woodland_navigation",
            executable="odom_occupancy_map.py",
            name="odom_occupancy_map",
            output="screen",
        ),
        DeclareLaunchArgument(
            "nav2_start_delay",
            default_value="5.0",
            description="Seconds to wait for sensors/SLAM before starting Nav2",
        ),
        # Nav2 is started a little later and brought up by our own lifecycle
        # starter (autostart=false). On Foxy the stock lifecycle_manager can hang
        # forever on a dropped service request; the starter times out and retries.
        TimerAction(
            period=LaunchConfiguration("nav2_start_delay"),
            actions=[
                IncludeLaunchDescription(
                    PythonLaunchDescriptionSource(
                        PathJoinSubstitution([
                            nav2_share, "launch", "navigation_launch.py"
                        ])
                    ),
                    launch_arguments={
                        "use_sim_time": "false",
                        "autostart": "false",
                        "params_file": nav2_params,
                        "default_bt_xml_filename": PathJoinSubstitution([
                            package_share, "config", "navigate_ackermann.xml"
                        ]),
                        "map_subscribe_transient_local": "true",
                    }.items(),
                ),
                Node(
                    package="woodland_navigation",
                    executable="nav2_lifecycle_starter.py",
                    name="nav2_lifecycle_starter",
                    output="screen",
                ),
            ],
        ),
        DeclareLaunchArgument(
            "use_rviz",
            default_value="true",
            description="Start RViz on the robot (set false when using remote_rviz.launch.py on a PC)",
        ),
        Node(
            condition=IfCondition(LaunchConfiguration("use_rviz")),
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
