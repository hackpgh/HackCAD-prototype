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
    include(CheckCXXCompilerFlag)
    check_cxx_compiler_flag(-Wmissing-designated-field-initializers HACKCAD_HAS_DESIGNATED_FIELD_WARNING)
    if(HACKCAD_HAS_DESIGNATED_FIELD_WARNING)
        target_compile_options(hackcad_warnings INTERFACE -Wmissing-designated-field-initializers)
    endif()
endif()
