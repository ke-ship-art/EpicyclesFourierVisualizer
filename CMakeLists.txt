cmake_minimum_required(VERSION 3.16)

project(EpicyclesFourierVisualizer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 2.5 COMPONENTS graphics window system QUIET)

add_library(epicycles_core
    src/Fourier.cpp
    src/Samples.cpp
)

target_include_directories(epicycles_core PUBLIC src)

add_executable(fourier_tests
    tests/fourier_tests.cpp
)

target_link_libraries(fourier_tests PRIVATE epicycles_core)

if(SFML_FOUND)
    add_executable(epicycles
        src/main.cpp
        src/Visualizer.cpp
    )

    target_link_libraries(epicycles PRIVATE epicycles_core sfml-graphics sfml-window sfml-system)
    target_compile_definitions(epicycles PRIVATE EPICYCLES_HAS_SFML=1)
else()
    message(WARNING "SFML was not found. The command-line tests will build, but the visualizer executable will be skipped.")
endif()
