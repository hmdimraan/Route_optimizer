cmake_minimum_required(VERSION 3.10)
project(LogisticsOptimizer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_definitions(-DGRAPHICS_API_OPENGL_21)

find_package(raylib REQUIRED)
add_executable(LogisticsOptimizer main.cpp)

if(WIN32)
  target_link_options(LogisticsOptimizer PRIVATE -Wl,--subsystem,console)
endif()

target_link_libraries(LogisticsOptimizer raylib)
