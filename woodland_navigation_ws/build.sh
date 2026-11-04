if [ ! -f /opt/ros/foxy/setup.bash ]; then
    echo "ROS Foxy is not installed at /opt/ros/foxy" >&2
    exit 1
fi
source /opt/ros/foxy/setup.bash
colcon build --cmake-clean-cache
source install/setup.bash