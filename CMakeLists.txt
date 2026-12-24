cmake_minimum_required(VERSION 3.25)
project(lu_tools VERSION 1.0.0 LANGUAGES CXX DESCRIPTION "All LU-Rebuilt tools in one download")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

add_executable(lu_tools WIN32 src/main.cpp src/window.cpp src/window.h src/tools.cpp src/tools.h src/tools.qrc)
target_link_libraries(lu_tools PRIVATE Qt6::Widgets Qt6::Network)

enable_testing()
add_executable(lu_tools_tests tests/lu_tools_tests.cpp src/window.cpp src/window.h src/tools.cpp src/tools.h src/tools.qrc)
target_include_directories(lu_tools_tests PRIVATE src)
target_link_libraries(lu_tools_tests PRIVATE Qt6::Widgets Qt6::Network)
add_test(NAME lu_tools_tests COMMAND lu_tools_tests)
