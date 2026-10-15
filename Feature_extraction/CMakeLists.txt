cmake_minimum_required(VERSION 3.20)

project(feature_extraction LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenCV CONFIG REQUIRED)

add_executable(feature_extraction
	feature_extraction.cpp
	src/image_input.cpp
	src/feature_extractor.cpp
	src/stereo_depth.cpp
)

target_include_directories(feature_extraction PRIVATE
	${PROJECT_SOURCE_DIR}/include
)

target_compile_options(feature_extraction PRIVATE
	$<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra>
)

target_link_libraries(feature_extraction PRIVATE
	${OpenCV_LIBS}
)

set_target_properties(feature_extraction PROPERTIES
	RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
