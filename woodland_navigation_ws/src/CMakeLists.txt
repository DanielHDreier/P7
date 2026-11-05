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
find_package(sensor_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(Eigen3 REQUIRED)
find_path(I2C_INCLUDE_DIR i2c/smbus.h)

rosidl_generate_interfaces(${PROJECT_NAME}
    msg/FeatureKeypoints.msg
    msg/MotionEstimate.msg
    DEPENDENCIES std_msgs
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

add_executable(feature_extraction_node
    modules/feature_extraction/feature_extraction.cpp
    modules/feature_extraction/sub_module/image_input.cpp
    modules/feature_extraction/sub_module/feature_extractor.cpp
)
target_include_directories(feature_extraction_node PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/modules/feature_extraction/include
)
target_link_libraries(feature_extraction_node PRIVATE ${OpenCV_LIBS})

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/modules/feature_extraction/images")
    install(DIRECTORY modules/feature_extraction/images/
        DESTINATION share/${PROJECT_NAME}/images
    )
endif()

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

add_executable(motion_estimation_node
    modules/motion_estimation/motion_estimation.cpp
)
target_link_libraries(motion_estimation_node ${OpenCV_LIBS})
ament_target_dependencies(motion_estimation_node
    rclcpp
)
rosidl_target_interfaces(motion_estimation_node
    ${PROJECT_NAME} "rosidl_typesupport_cpp"
)

add_executable(visual_odom_adapter
    modules/navigation/visual_odom_adapter.cpp
)
ament_target_dependencies(visual_odom_adapter
    rclcpp
    nav_msgs
)
rosidl_target_interfaces(visual_odom_adapter
    ${PROJECT_NAME} "rosidl_typesupport_cpp"
)

add_executable(arduino_base_controller
    modules/navigation/arduino_base_controller.cpp
)
ament_target_dependencies(arduino_base_controller
    rclcpp
    geometry_msgs
)

add_executable(obstacle_detection_node
    modules/obstacle_detection/obstacle_detection.cpp
    modules/feature_extraction/sub_module/camera_position.cpp
)
target_include_directories(obstacle_detection_node PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/modules/feature_extraction/include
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
        modules/imu/imu_calibration_node.cpp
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
    feature_extraction_node
    kalman_fusion_node
    motion_estimation_node
    visual_odom_adapter
    arduino_base_controller
    obstacle_detection_node
    DESTINATION lib/${PROJECT_NAME}
)

if(TARGET imu_node)
    install(TARGETS imu_node DESTINATION lib/${PROJECT_NAME})
endif()

if(TARGET imu_calibration_node)
    install(TARGETS imu_calibration_node DESTINATION lib/${PROJECT_NAME})
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/launch")
    install(DIRECTORY launch/
        DESTINATION share/${PROJECT_NAME}/launch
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
