cmake_minimum_required(VERSION 3.16)

project(EpicyclesFourierVisualizer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EPICYCLES_REQUIRE_GUI "Fail if SFML GUI dependencies are missing" OFF)
include(CTest)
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

add_test(NAME fourier_core COMMAND fourier_tests)

if(SFML_FOUND)
    add_executable(epicycles
        src/main.cpp
        src/Visualizer.cpp
    )

    target_link_libraries(epicycles PRIVATE epicycles_core sfml-graphics sfml-window sfml-system)
    target_compile_definitions(epicycles PRIVATE EPICYCLES_HAS_SFML=1)
    if(WIN32)
        add_custom_command(TARGET epicycles POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:sfml-graphics> $<TARGET_FILE_DIR:epicycles>
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:sfml-window> $<TARGET_FILE_DIR:epicycles>
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:sfml-system> $<TARGET_FILE_DIR:epicycles>)
    endif()
else()
    if(EPICYCLES_REQUIRE_GUI)
        message(FATAL_ERROR "SFML 2.x is required for this GUI release.")
    endif()
    message(WARNING "SFML was not found. The command-line tests will build, but the visualizer executable will be skipped.")
endif()
