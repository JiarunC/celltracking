cmake_minimum_required(VERSION 3.22)
project(CellTracking)

## OpenCV 5.0 requires C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

## Locate the pre-built OpenCV installation. If CMake cannot find it
## automatically, pass the path explicitly:
set(OpenCV_DIR "C:/Users/jcrtv/opencv/build")
find_package(OpenCV REQUIRED)

add_executable(CellTracking main.cpp vis.h
        seg.h)
target_link_libraries(CellTracking PRIVATE ${OpenCV_LIBS})