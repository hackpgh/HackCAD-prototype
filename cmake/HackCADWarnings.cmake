# Warnings for HackCAD's own code; the headers of libraries are system headers and stay silent.
option(HACKCAD_WARNINGS_AS_ERRORS "Stop on compiler warnings" ON)

add_library(hackcad_warnings INTERFACE)
if(MSVC) # clang-cl too: it reads /W4 as -Wall -Wextra
    target_compile_options(hackcad_warnings INTERFACE
        /W4 $<$<CXX_COMPILER_ID:Clang>:-Wpedantic> $<$<BOOL:${HACKCAD_WARNINGS_AS_ERRORS}>:/WX>)
else()
    target_compile_options(hackcad_warnings INTERFACE
        -Wall -Wextra -Wpedantic $<$<BOOL:${HACKCAD_WARNINGS_AS_ERRORS}>:-Werror>)
    # Newer versions of clang have this in -Wextra, Apple's does not: without it, only Linux and Windows fail.
    # build.warnings fails when a compiler lacks it (probe_designated_field).
    include(CheckCXXCompilerFlag)
    check_cxx_compiler_flag(-Wmissing-designated-field-initializers HACKCAD_HAS_DESIGNATED_FIELD_WARNING)
    if(HACKCAD_HAS_DESIGNATED_FIELD_WARNING)
        target_compile_options(hackcad_warnings INTERFACE -Wmissing-designated-field-initializers)
    endif()
    # The names Linux and Windows refuse, refused here too (#179). C++ only: Objective-C++ has @interface.
    target_compile_options(hackcad_warnings INTERFACE
        "$<$<COMPILE_LANGUAGE:CXX>:SHELL:-include \"${CMAKE_CURRENT_LIST_DIR}/portability_prelude.h\">")
endif()

# libc++ (macOS, iPadOS, WebAssembly) pulls in headers nobody asked for, and its std::array iterator is a pointer:
# without these, a missing #include and `const char *p = array.begin()` stop only Linux or Windows (#179).
include(CheckCXXSourceCompiles)
check_cxx_source_compiles("#include <version>\n#ifndef _LIBCPP_VERSION\n#error\n#endif\nint main() {}"
    HACKCAD_HAS_LIBCXX)
if(HACKCAD_HAS_LIBCXX)
    target_compile_definitions(hackcad_warnings INTERFACE
        _LIBCPP_REMOVE_TRANSITIVE_INCLUDES _LIBCPP_ABI_USE_WRAP_ITER_IN_STD_ARRAY)
endif()
