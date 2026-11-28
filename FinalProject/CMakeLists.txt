cmake_minimum_required(VERSION 3.20)

project(FinalProject LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#use a system installed version if possible, otherwise build the submodule
set(OPENCV_COMPONENTS core imgproc highgui videoio imgcodecs flann)
find_package(OpenCV 5 QUIET CONFIG COMPONENTS ${OPENCV_COMPONENTS} features geometry calib stereo)
if(NOT OpenCV_FOUND)
    find_package(OpenCV 4.5.2 QUIET CONFIG COMPONENTS ${OPENCV_COMPONENTS} features2d calib3d)
endif()

if(NOT OpenCV_FOUND)
    set(OPENCV_SOURCE "${PROJECT_SOURCE_DIR}/../external/opencv")
    set(OPENCV_BUILD "${OPENCV_SOURCE}/build")
    if(NOT EXISTS "${OPENCV_BUILD}/OpenCVConfig.cmake")
        if(NOT EXISTS "${OPENCV_SOURCE}/CMakeLists.txt")
            message(FATAL_ERROR "OpenCV not found. Run 'git submodule update --init --recursive'.")
        endif()
        message(STATUS "Building shared OpenCV (first build only)")
        execute_process(
            COMMAND ${CMAKE_COMMAND} -S "${OPENCV_SOURCE}" -B "${OPENCV_BUILD}"
                -DCMAKE_BUILD_TYPE=Release
                -DBUILD_LIST=core,imgproc,highgui,videoio,imgcodecs,calib,geometry,features,flann,stereo
                -DBUILD_TESTS=OFF
                -DBUILD_PERF_TESTS=OFF 
                -DBUILD_EXAMPLES=OFF
                -DBUILD_opencv_apps=OFF
            COMMAND_ERROR_IS_FATAL ANY
        )
        execute_process(
            COMMAND ${CMAKE_COMMAND} --build "${OPENCV_BUILD}" --parallel 8
            COMMAND_ERROR_IS_FATAL ANY
        )
    endif()
    unset(OpenCV_DIR CACHE)
    find_package(OpenCV 5 REQUIRED CONFIG COMPONENTS ${OPENCV_COMPONENTS} features geometry calib stereo
        PATHS "${OPENCV_BUILD}" NO_DEFAULT_PATH)
endif()
message(STATUS "Using OpenCV ${OpenCV_VERSION}: ${OpenCV_DIR}")

find_package(Threads REQUIRED)

# GLFW
find_package(glfw3 3.3 QUIET CONFIG)
if(NOT TARGET glfw)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    add_subdirectory("${PROJECT_SOURCE_DIR}/../external/glfw" external/glfw)
endif()

# GLAD 2: use an installed library or generate the OpenGL 3.3 loader.
find_package(glad 2 QUIET CONFIG)
if(TARGET glad::glad)
    set(GLAD_TARGET glad::glad)
else()
    find_package(Glad QUIET CONFIG)
    if(NOT COMMAND glad_add_library)
        add_subdirectory("${PROJECT_SOURCE_DIR}/../external/glad/cmake" glad_cmake)
    endif()
    glad_add_library(glad STATIC REPRODUCIBLE API gl:core=3.3)
    set(GLAD_TARGET glad)
endif()

# Project files
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
)

file(GLOB_RECURSE PROJECT_HEADERS CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/include/*.hpp"
    "${PROJECT_SOURCE_DIR}/include/*.h"
)

add_executable(${PROJECT_NAME}
    ${PROJECT_SOURCES}
    ${PROJECT_HEADERS}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    ${OpenCV_LIBS}
    glfw
    ${GLAD_TARGET}
    Threads::Threads
)
