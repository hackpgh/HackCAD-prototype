# Finds the libraries, and says what to do about all that are missing at once (R-APP-901 C7).

# Building Eigen leaves a note in ~/.cmake/packages that points into vcpkg's work folder. Without this line a
# build without vcpkg would pick that up as an installed library.
set(CMAKE_FIND_USE_PACKAGE_REGISTRY OFF)

set(HACKCAD_MISSING "")

# hackcad_find(<package> <oldest version> <name people know> [COMPONENTS ...])
# The version is compared here: Open CASCADE's own version file accepts nothing but an exact match.
macro(hackcad_find package version name)
    find_package(${package} CONFIG QUIET ${ARGN})
    if(NOT ${package}_FOUND)
        list(APPEND HACKCAD_MISSING "${name} ${version} or newer")
    elseif(${package}_VERSION VERSION_LESS ${version})
        list(APPEND HACKCAD_MISSING "${name} ${version} or newer (found ${${package}_VERSION}: ${${package}_DIR})")
    endif()
endmacro()

hackcad_find(OpenCASCADE 8.0 "Open CASCADE")
hackcad_find(Eigen3 5.0 "Eigen")
hackcad_find(unofficial-planegcs 26.3 "PlaneGCS")
if(HACKCAD_BUILD_SHELL)
    hackcad_find(Qt6 6.8 "Qt" COMPONENTS Widgets Network PrintSupport)
    hackcad_find(Dawn 0 "Dawn") # its package carries no version
endif()
if(BUILD_TESTING)
    hackcad_find(GTest 1.15 "GoogleTest")
    if(HACKCAD_BUILD_SHELL AND Qt6_FOUND)
        hackcad_find(Qt6 6.8 "Qt with its Test module" COMPONENTS Test)
    endif()
endif()

if(HACKCAD_MISSING)
    list(JOIN HACKCAD_MISSING "\n  " hackcad_missing)
    if(HACKCAD_HOST_PRESET)
        set(hackcad_preset "${HACKCAD_HOST_PRESET}")
        set(hackcad_command "cmake --preset ${hackcad_preset} && cmake --build --preset ${hackcad_preset}")
    else()
        set(hackcad_command "cmake --preset <name> (there is no preset for this computer yet; with VCPKG_ROOT set, "
            "the plain commands use vcpkg too)")
        list(JOIN hackcad_command "" hackcad_command)
    endif()
    message(FATAL_ERROR
        "These libraries were not found:\n  ${hackcad_missing}\n"
        "Let vcpkg build the pinned versions: set VCPKG_ROOT to a vcpkg folder and run\n"
        "  ${hackcad_command}\n"
        "Or install them and name their folders in CMAKE_PREFIX_PATH. "
        "Delete ${CMAKE_BINARY_DIR} before using that folder again.")
endif()

foreach(package IN ITEMS OpenCASCADE Eigen3 unofficial-planegcs GTest Qt6 Dawn)
    if(${package}_FOUND)
        message(STATUS "${package} ${${package}_VERSION}: ${${package}_DIR}")
    endif()
endforeach()
