# One passing and one failing GoogleTest case (R-APP-902 TC-3). EXPECTED=2 corrects the failing one.
cmake_minimum_required(VERSION 3.21)
project(FailingTest LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_MAP_IMPORTED_CONFIG_RELWITHDEBINFO "RelWithDebInfo;Release;") # as vcpkg's toolchain does
enable_testing()
find_package(GTest CONFIG REQUIRED)
include("${HACKCAD_SOURCE_DIR}/cmake/HackCADTests.cmake")
add_executable(sample sample_test.cpp)
target_compile_definitions(sample PRIVATE EXPECTED=${EXPECTED})
hackcad_add_core_tests(sample)
