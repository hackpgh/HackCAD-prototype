# Builds PlaneGCS alone (see portfile.cmake). HackCAD's own file, MIT.
cmake_minimum_required(VERSION 3.21)
project(planegcs VERSION 26.3 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23) # GCS.cpp calls std::unreachable
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Eigen3 CONFIG REQUIRED)
include(GNUInstallDirs)

set(dir Sketcher/App/planegcs)
add_library(planegcs ${dir}/Constraints.cpp ${dir}/GCS.cpp ${dir}/Geo.cpp ${dir}/qp_eq.cpp ${dir}/SubSystem.cpp)
target_include_directories(planegcs
    PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>" "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/planegcs>"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/standalone")
target_link_libraries(planegcs PUBLIC Eigen3::Eigen)
# FreeCAD reaches these through its precompiled header, which is not taken.
target_precompile_headers(planegcs PRIVATE <algorithm> <cassert> <cmath> <iterator> <numbers>)
# FreeCAD builds it with EIGEN_NO_DEBUG: Eigen's assertions once stopped its SparseQR (see GCS.cpp).
target_compile_definitions(planegcs PRIVATE EIGEN_NO_DEBUG)
if(BUILD_SHARED_LIBS)
    target_compile_definitions(planegcs PUBLIC PLANEGCS_SHARED PRIVATE PLANEGCS_BUILDING)
endif()
# HackCAD builds the constraints itself, to read their gradients; only some classes are marked for export.
set_target_properties(planegcs PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION ${PROJECT_VERSION}
    WINDOWS_EXPORT_ALL_SYMBOLS ON)
if(WIN32)
    target_compile_definitions(planegcs PRIVATE NOMINMAX)
endif()

install(TARGETS planegcs EXPORT unofficial-planegcs-targets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES ${dir}/Constraints.h ${dir}/GCS.h ${dir}/Geo.h ${dir}/qp_eq.h ${dir}/SubSystem.h ${dir}/Util.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/planegcs/${dir})
install(FILES Sketcher/SketcherGlobal.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/planegcs/Sketcher)
install(EXPORT unofficial-planegcs-targets NAMESPACE unofficial::planegcs::
    DESTINATION share/unofficial-planegcs)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/unofficial-planegcs-config.cmake"
"include(CMakeFindDependencyMacro)
find_dependency(Eigen3 CONFIG)
include(\"\${CMAKE_CURRENT_LIST_DIR}/unofficial-planegcs-targets.cmake\")
")
include(CMakePackageConfigHelpers)
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/unofficial-planegcs-config-version.cmake"
    COMPATIBILITY ExactVersion)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/unofficial-planegcs-config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/unofficial-planegcs-config-version.cmake" DESTINATION share/unofficial-planegcs)
