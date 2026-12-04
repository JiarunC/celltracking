cmake_minimum_required(VERSION 4.4)

project(CellTrack VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_PREFIX_PATH ${QT_PATH})
# set(OpenCV_DIR ${})
include(InstallRequiredSystemLibraries)
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Concurrent Core)
find_package(OpenCV REQUIRED)

qt_standard_project_setup(REQUIRES 6.10)

# Content of downloaded design from Figma to Qt or similar
if (EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

qt_add_executable(celltrack
    main.cpp
)
if (MSVC)
    target_compile_options(celltrack PUBLIC "/Zc:__cplusplus")
    add_compile_options(/Zc:__cplusplus)
endif ()

qt_add_qml_module(celltrack
    URI CT
    QML_FILES
        Main.qml
    SOURCES
        backend/BackendEntry.h
        backend/vis.h
        backend/seg.h
        backend/trellis.h
        backend/nodes.h
        backend/viterbi.h
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(celltrack PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.celltrack
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(celltrack
    PRIVATE Qt6::Quick Qt6::Core Qt6::QuickControls2 Qt6::Concurrent
    PRIVATE ${OpenCV_LIBS}
)

target_include_directories(celltrack
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/backend
)

if (WIN32)
    install(IMPORTED_RUNTIME_ARTIFACTS opencv_world
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif ()

install(TARGETS celltrack
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

qt_generate_deploy_qml_app_script(
        TARGET celltrack
        OUTPUT_SCRIPT deploy_script
)
install(SCRIPT ${deploy_script})


set (CPACK_PACKAGE_EXECUTABLES "celltrack" "CellTrack")
include(CPack)
