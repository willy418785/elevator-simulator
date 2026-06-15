cmake_minimum_required(VERSION 3.16)

project(elevator_simulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(elevator_core
    src/Elevator.cpp
    src/Organizer.cpp
    src/UI.cpp
)

target_include_directories(elevator_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(elevator_core
    PUBLIC
        Threads::Threads
)

add_executable(elevator_simulator
    src/main.cpp
)

target_link_libraries(elevator_simulator
    PRIVATE
        elevator_core
)

