cmake_minimum_required(VERSION 3.21)
project(HackCAD LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

add_library(hackcad_core src/core/title.cpp)          # no Qt: tested on its own
target_include_directories(hackcad_core PUBLIC src/core)

qt_add_executable(HackCAD src/main.cpp)
target_link_libraries(HackCAD PRIVATE Qt6::Widgets hackcad_core)

enable_testing()
qt_add_executable(core_tests tests/core_tests.cpp)
target_link_libraries(core_tests PRIVATE Qt6::Test hackcad_core)
add_test(NAME core_tests COMMAND core_tests)
