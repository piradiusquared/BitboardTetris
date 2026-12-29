cmake_minimum_required(VERSION 3.16)

project(TetrisBot)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_HEADLESS "Build without UI" OFF)

find_package(raylib REQUIRED)

IF(BUILD_HEADLESS)
    add_executable(tetris
        src/train.cpp
        src/ai.cpp
        src/engine.cpp
    )

else()

    add_executable(tetris
        src/main.cpp
        src/engine.cpp
        src/ui.cpp
        src/ai.cpp
        src/replay.cpp
    )

    target_link_libraries(tetris PRIVATE raylib)

endif()

target_include_directories(tetris PRIVATE ./include)

