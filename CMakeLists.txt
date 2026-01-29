cmake_minimum_required(VERSION 3.15)
project(BasketballTracker)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set OpenCV path for pre-built binaries (vc16 for Visual Studio 2019/2022)
set(OpenCV_DIR "C:/Users/Dhruv Mitra/Downloads/opencv/build/x64/vc16/lib" CACHE PATH "Path to OpenCV library directory")

# Find OpenCV
find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

# Eigen3 - directly set include path from vcpkg
include_directories(${CMAKE_SOURCE_DIR}/vcpkg/installed/x64-windows/include/eigen3)

# ONNX Runtime - adjust path to your installation
set(ONNXRUNTIME_ROOT_PATH "" CACHE PATH "Path to ONNX Runtime root directory")
if(NOT ONNXRUNTIME_ROOT_PATH)
    message(WARNING "ONNXRUNTIME_ROOT_PATH not set. Please provide the path to ONNX Runtime.")
endif()

include_directories(${ONNXRUNTIME_ROOT_PATH}/include)
link_directories(${ONNXRUNTIME_ROOT_PATH}/lib)

# ByteTrack source files
set(BYTETRACK_SOURCES
    src/bytetrack/BYTETracker.cpp
    src/bytetrack/KalmanFilter.cpp
    src/bytetrack/lapjv.cpp
    src/bytetrack/STrack.cpp
)

# Project source files
set(PROJECT_SOURCES
    src/main.cpp
    src/YOLOv8Detector.cpp
    src/utils.cpp
)

add_executable(basketball_tracker 
    ${PROJECT_SOURCES}
    ${BYTETRACK_SOURCES}
)

target_include_directories(basketball_tracker PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/bytetrack
)

target_link_libraries(basketball_tracker 
    ${OpenCV_LIBS}
    onnxruntime
)

# Copy config files to build directory
configure_file(${CMAKE_SOURCE_DIR}/config/tracker_config.yaml 
               ${CMAKE_BINARY_DIR}/tracker_config.yaml COPYONLY)
