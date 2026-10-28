cmake_minimum_required(VERSION 3.8)
project(woodland_navigation)

if(NOT CMAKE_CXX_STANDARD)
	set(CMAKE_CXX_STANDARD 17)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ament_cmake REQUIRED)
find_package(OpenCV REQUIRED)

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

add_executable(motion_estimation_node
	modules/motion_estimation/motion_estimation.cpp
)

add_executable(navigation_node
	modules/navigation/navigation.cpp
)

add_executable(obstacle_detection_node
	modules/obstacle_detection/obstacle_detection.cpp
	modules/feature_extraction/sub_module/camera_position.cpp
)
target_include_directories(obstacle_detection_node PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/modules/feature_extraction/include
)

install(TARGETS
	feature_extraction_node
	kalman_fusion_node
	motion_estimation_node
	navigation_node
	obstacle_detection_node
	DESTINATION lib/${PROJECT_NAME}
)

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

ament_package()
