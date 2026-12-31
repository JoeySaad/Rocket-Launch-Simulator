cmake_minimum_required(VERSION 4.3)
project(Final_Project)

set(CMAKE_CXX_STANDARD 20)

include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        raylib
        URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(raylib)

add_executable(Final_Project
        main.cpp
        Rocket.cpp
        Rocket.h
        Simulation.cpp
        Simulation.h
        Graphics.cpp
        Graphics.h
)

target_link_libraries(Final_Project PRIVATE raylib)

target_compile_definitions(
        Final_Project PRIVATE
        ROCKET_PROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)