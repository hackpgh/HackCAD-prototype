# Decides, before project(), where the libraries come from (R-APP-901 C6-C8).
#
# HACKCAD_LIBRARIES  auto   vcpkg when VCPKG_ROOT is set, otherwise the libraries installed on this computer
#                    vcpkg  what the presets ask for; stops when VCPKG_ROOT is not set
#                    system the installed libraries, even when VCPKG_ROOT is set
# HACKCAD_QT         auto      an installed Qt 6 found through CMAKE_PREFIX_PATH or Qt6_DIR, otherwise vcpkg's
#                    installed / vcpkg  one or the other
#
# Each choice is made once per build folder: building again from a terminal without these environment
# variables must not switch libraries halfway.

set(HACKCAD_LIBRARIES "auto" CACHE STRING "Where the libraries come from: auto, vcpkg or system")
set_property(CACHE HACKCAD_LIBRARIES PROPERTY STRINGS auto vcpkg system)
set(HACKCAD_QT "auto" CACHE STRING "Where Qt comes from when vcpkg is used: auto, installed or vcpkg")
set_property(CACHE HACKCAD_QT PROPERTY STRINGS auto installed vcpkg)

# The preset and the vcpkg triplet (shared libraries) of this computer.
cmake_host_system_information(RESULT hackcad_arch QUERY OS_PLATFORM)
if(hackcad_arch MATCHES "^(arm64|ARM64|aarch64)$")
    set(hackcad_arch arm64)
else()
    set(hackcad_arch x64)
endif()
if(CMAKE_HOST_WIN32)
    set(HACKCAD_HOST_PRESET "win-${hackcad_arch}")
    set(HACKCAD_HOST_TRIPLET "${hackcad_arch}-windows")
elseif(CMAKE_HOST_APPLE)
    set(HACKCAD_HOST_PRESET "mac-${hackcad_arch}")
    set(HACKCAD_HOST_TRIPLET "${hackcad_arch}-osx-dynamic")
else()
    set(HACKCAD_HOST_PRESET "linux-${hackcad_arch}")
    set(HACKCAD_HOST_TRIPLET "${hackcad_arch}-linux-dynamic")
endif()
if(NOT HACKCAD_HOST_PRESET MATCHES "^(mac-arm64|linux-x64|win-x64)$")
    set(HACKCAD_HOST_PRESET "") # such a computer builds with the plain commands
endif()

if(NOT CMAKE_TOOLCHAIN_FILE AND NOT HACKCAD_LIBRARIES STREQUAL "system")
    if(DEFINED ENV{VCPKG_ROOT})
        file(TO_CMAKE_PATH "$ENV{VCPKG_ROOT}" hackcad_vcpkg)
        set(CMAKE_TOOLCHAIN_FILE "${hackcad_vcpkg}/scripts/buildsystems/vcpkg.cmake"
            CACHE FILEPATH "Chosen because VCPKG_ROOT was set")
    elseif(HACKCAD_LIBRARIES STREQUAL "vcpkg")
        message(FATAL_ERROR
            "VCPKG_ROOT is not set. The presets take every library from vcpkg: clone "
            "https://github.com/microsoft/vcpkg, run its bootstrap script, set VCPKG_ROOT to that folder "
            "and run the same command again.")
    endif()
endif()

if(CMAKE_TOOLCHAIN_FILE MATCHES "vcpkg\\.cmake$")
    set(VCPKG_TARGET_TRIPLET "${HACKCAD_HOST_TRIPLET}" CACHE STRING "vcpkg triplet")
    # Same triplet for build tools, or vcpkg builds Qt a second time just for its code generators.
    set(VCPKG_HOST_TRIPLET "${HACKCAD_HOST_TRIPLET}" CACHE STRING "vcpkg triplet of build tools")

    if(NOT DEFINED HACKCAD_QT_FROM)
        set(hackcad_qt "${HACKCAD_QT}")
        if(hackcad_qt STREQUAL "auto")
            set(hackcad_qt vcpkg)
            file(TO_CMAKE_PATH "$ENV{CMAKE_PREFIX_PATH}" hackcad_prefixes)
            foreach(prefix IN LISTS CMAKE_PREFIX_PATH hackcad_prefixes)
                if(EXISTS "${prefix}/lib/cmake/Qt6/Qt6Config.cmake")
                    set(hackcad_qt installed)
                endif()
            endforeach()
            if(Qt6_DIR)
                set(hackcad_qt installed)
            endif()
        endif()
        set(HACKCAD_QT_FROM "${hackcad_qt}" CACHE INTERNAL "Where this build folder takes Qt from")
    endif()

    set(VCPKG_MANIFEST_FEATURES "")
    if(BUILD_TESTING)
        list(APPEND VCPKG_MANIFEST_FEATURES tests)
    endif()
    if(HACKCAD_BUILD_SHELL)
        list(APPEND VCPKG_MANIFEST_FEATURES renderer)
        message(STATUS "Qt 6: ${HACKCAD_QT_FROM}")
        if(HACKCAD_QT_FROM STREQUAL "vcpkg")
            list(APPEND VCPKG_MANIFEST_FEATURES shell)
        endif()
    endif()
endif()
