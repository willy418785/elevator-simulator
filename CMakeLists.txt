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

enable_testing()

function(add_elevator_test test_name source_file)
    add_executable(${test_name}
        ${source_file}
    )

    target_include_directories(${test_name}
        PRIVATE
            ${PROJECT_SOURCE_DIR}/tests
    )

    target_link_libraries(${test_name}
        PRIVATE
            elevator_core
    )

    add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

add_elevator_test(elevator_tests tests/elevator_tests.cpp)
add_elevator_test(organizer_tests tests/organizer_tests.cpp)
add_elevator_test(ui_tests tests/ui_tests.cpp)
add_elevator_test(integration_tests tests/integration_tests.cpp)
