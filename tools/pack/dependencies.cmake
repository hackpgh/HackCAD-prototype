# The shared libraries that the app and its Qt plugins load, found the way the system's loader finds them (R-APP-910 C3).
# Run by tools/pack/common.py (runtime_dependencies): cmake -DINPUT=<file> -P dependencies.cmake, where <file> sets PLATFORM (macos,
# linux or windows), EXECUTABLES, MODULES, DIRECTORIES and OUTPUT. Each line of OUTPUT is "found <path>" or "missing <name>".
cmake_minimum_required(VERSION 3.21)
include("${INPUT}")

if(PLATFORM STREQUAL "macos")
    set(CMAKE_GET_RUNTIME_DEPENDENCIES_PLATFORM "macos+macho")
    set(CMAKE_GET_RUNTIME_DEPENDENCIES_TOOL "otool")
    set(system "^/System/" "^/usr/lib/")
    set(skipped "")
elseif(PLATFORM STREQUAL "linux")
    set(CMAKE_GET_RUNTIME_DEPENDENCIES_PLATFORM "linux+elf")
    set(CMAKE_GET_RUNTIME_DEPENDENCIES_TOOL "objdump")
    set(system "")
    set(skipped "^ld-linux" "^linux-vdso")
else()
    set(CMAKE_GET_RUNTIME_DEPENDENCIES_PLATFORM "windows+pe")
    set(CMAKE_GET_RUNTIME_DEPENDENCIES_TOOL "dumpbin")
    set(system "[/\\\\][Ss]ystem32[/\\\\]" "[/\\\\][Ww]in[Ss]x[Ss][/\\\\]")
    set(skipped "^api-ms-" "^ext-ms-")
endif()

file(GET_RUNTIME_DEPENDENCIES
    EXECUTABLES ${EXECUTABLES}
    MODULES ${MODULES}
    DIRECTORIES ${DIRECTORIES}
    PRE_EXCLUDE_REGEXES ${skipped}
    POST_EXCLUDE_REGEXES ${system}
    RESOLVED_DEPENDENCIES_VAR found
    UNRESOLVED_DEPENDENCIES_VAR missing)

set(lines "")
foreach(path IN LISTS found)
    string(APPEND lines "found ${path}\n")
endforeach()
foreach(name IN LISTS missing)
    string(APPEND lines "missing ${name}\n")
endforeach()
file(WRITE "${OUTPUT}" "${lines}")
