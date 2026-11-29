cmake_minimum_required(VERSION 3.8)
project(woodland_navigation)

if(NOT CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 17)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ament_cmake REQUIRED)
find_package(OpenCV REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(std_msgs REQUIRED)
find_package(builtin_interfaces REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(Eigen3 REQUIRED)
find_path(I2C_INCLUDE_DIR i2c/smbus.h)

rosidl_generate_interfaces(${PROJECT_NAME}
    msg/FeatureKeypoints.msg
    msg/VisualOdometryIncrement.msg
    DEPENDENCIES std_msgs builtin_interfaces
)

find_path(ZED_INCLUDE_DIR sl/Camera.hpp
        PATHS /usr/local/zed/include)
find_library(ZED_LIBRARY NAMES sl_zed
        PATHS /usr/local/zed/lib)
find_path(CUDA_INCLUDE_DIR cuda.h
        PATHS /usr/local/cuda/include)
find_path(POPSIFT_INCLUDE_DIR popsift/popsift.h
        PATHS /usr/local/include /usr/include)
find_library(POPSIFT_LIBRARY NAMES popsift
        PATHS /usr/local/lib /usr/lib /usr/lib/aarch64-linux-gnu)

if(NOT ZED_INCLUDE_DIR OR NOT ZED_LIBRARY OR NOT CUDA_INCLUDE_DIR OR
   NOT POPSIFT_INCLUDE_DIR OR NOT POPSIFT_LIBRARY)
    message(WARNING
        "ZED SDK, CUDA, or PopSift dependencies not found; zed_sdk will not be built. "
        "Install the dependencies or set ZED_INCLUDE_DIR, ZED_LIBRARY, "
        "CUDA_INCLUDE_DIR, POPSIFT_INCLUDE_DIR, and POPSIFT_LIBRARY.")
else()
    add_executable(zed_sdk
        modules/feature_extraction/feature_extracion_sdk.cpp
    )
    target_include_directories(zed_sdk PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/modules/feature_extraction/include
        ${ZED_INCLUDE_DIR}
        ${CUDA_INCLUDE_DIR}
        ${POPSIFT_INCLUDE_DIR}
    )
    target_link_libraries(zed_sdk
        ${ZED_LIBRARY}
        ${OpenCV_LIBS}
        ${POPSIFT_LIBRARY}
    )
    ament_target_dependencies(zed_sdk
        rclcpp
        std_msgs
        sensor_msgs
    )
    rosidl_target_interfaces(zed_sdk
        ${PROJECT_NAME} "rosidl_typesupport_cpp"
    )
    set_target_properties(zed_sdk PROPERTIES
        INSTALL_RPATH "/usr/local/zed/lib"
        BUILD_RPATH "/usr/local/zed/lib"
    )
    install(TARGETS zed_sdk DESTINATION lib/${PROJECT_NAME})
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/modules/feature_extraction/images")
    install(DIRECTORY modules/feature_extraction/images/
        DESTINATION share/${PROJECT_NAME}/images
    )
endif()

add_executable(motion_estimation_node
    modules/motion_estimation/motion_estimation.cpp
)
target_link_libraries(motion_estimation_node ${OpenCV_LIBS} Eigen3::Eigen)
ament_target_dependencies(motion_estimation_node
    rclcpp
    nav_msgs
)
rosidl_target_interfaces(motion_estimation_node
    ${PROJECT_NAME} "rosidl_typesupport_cpp"
)

add_executable(kalman_fusion_node
    modules/kalman_Fusion/kalman_fusion.cpp
)
target_link_libraries(kalman_fusion_node Eigen3::Eigen)
ament_target_dependencies(kalman_fusion_node
    rclcpp
    nav_msgs
    sensor_msgs
    geometry_msgs
    tf2_ros
)

# 3D error-state Kalman filter (Eq 6-9): a ROS-free library, the fusion node
# and its unit tests.
add_library(eskf STATIC
    modules/kalman_Fusion/eskf.cpp
)
target_include_directories(eskf PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/modules/kalman_Fusion
)
target_link_libraries(eskf PUBLIC Eigen3::Eigen)
set_target_properties(eskf PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_executable(eskf_fusion_node
    modules/kalman_Fusion/eskf_fusion_node.cpp
)
target_link_libraries(eskf_fusion_node eskf)
ament_target_dependencies(eskf_fusion_node
    rclcpp
    nav_msgs
    sensor_msgs
    geometry_msgs
    tf2_ros
)
rosidl_target_interfaces(eskf_fusion_node
    ${PROJECT_NAME} "rosidl_typesupport_cpp"
)

if(BUILD_TESTING)
    # Foxy's gtest_vendor declares cmake_minimum_required(2.8.12), which
    # CMake >= 4 refuses unless a policy minimum is given.
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    find_package(ament_cmake_gtest REQUIRED)
    ament_add_gtest(test_eskf test/test_eskf.cpp)
    if(TARGET test_eskf)
        target_link_libraries(test_eskf eskf)
    endif()
endif()

add_executable(arduino_base_controller
    modules/navigation/arduino_base_controller.cpp
)
ament_target_dependencies(arduino_base_controller
    rclcpp
    geometry_msgs
)

# --- IMU and Calibration Nodes ---
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/modules/imu/imu.cpp" AND I2C_INCLUDE_DIR)
    add_executable(imu_node
        modules/imu/imu.cpp
    )
    target_include_directories(imu_node PRIVATE
        ${I2C_INCLUDE_DIR}
    )
    target_link_libraries(imu_node
        i2c
    )
    ament_target_dependencies(imu_node
        rclcpp
        sensor_msgs
    )

    # Interactive calibration client node
    add_executable(imu_calibration_node
        modules/imu/imu_calibraiton/imu_calibration_node.cpp
    )
    ament_target_dependencies(imu_calibration_node
        rclcpp
    )
else()
    message(WARNING
        "imu_node and imu_calibration_node will not be built because i2c/smbus.h was not found. "
        "Install libi2c-dev on the target system.")
endif()

# --- Installation Targets ---
install(TARGETS
    motion_estimation_node
    kalman_fusion_node
    eskf_fusion_node
    arduino_base_controller
    DESTINATION lib/${PROJECT_NAME}
)

if(TARGET imu_node)
    install(TARGETS imu_node DESTINATION lib/${PROJECT_NAME})
endif()

if(TARGET imu_calibration_node)
    install(TARGETS imu_calibration_node DESTINATION lib/${PROJECT_NAME})
endif()

install(PROGRAMS
    modules/imu/imu_calibraiton/imu_calibration.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME imu_calibration.py
)

install(PROGRAMS
    scripts/navigate_to_pose.py
    scripts/depth_occupancy_grid.py
    scripts/odom_occupancy_map.py
    scripts/nav2_lifecycle_starter.py
    scripts/nav_terminal.py
    scripts/odom_test.py
    scripts/tf_relay.py
    DESTINATION lib/${PROJECT_NAME}
)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/launch")
    install(DIRECTORY launch/
        DESTINATION share/${PROJECT_NAME}/launch
    )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/rviz")
    install(DIRECTORY rviz/
        DESTINATION share/${PROJECT_NAME}/rviz
    )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config")
    install(DIRECTORY config/
        DESTINATION share/${PROJECT_NAME}/config
    )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/scripts")
    install(PROGRAMS
        scripts/drive_keyboard.py
        scripts/record_drive.sh
        DESTINATION lib/${PROJECT_NAME}
    )
endif()

ament_package()
