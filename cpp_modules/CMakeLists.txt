cmake_minimum_required(VERSION 3.22)
project(CellTracking)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(OpenCV_DIR "C:/Users/jcrtv/opencv/build")
find_package(OpenCV REQUIRED)

add_executable(CellTracking main.cpp vis.h
        seg.h
        tracking.h
        trellis.h
        nodes.h
        viterbi.h)
target_link_libraries(CellTracking PRIVATE ${OpenCV_LIBS})