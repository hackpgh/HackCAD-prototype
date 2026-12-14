# Warnings for HackCAD's own code; the headers of libraries are system headers and stay silent.
option(HACKCAD_WARNINGS_AS_ERRORS "Stop on compiler warnings" ON)

add_library(hackcad_warnings INTERFACE)
if(MSVC) # clang-cl too: it reads /W4 as -Wall -Wextra
    target_compile_options(hackcad_warnings INTERFACE
        /W4 $<$<CXX_COMPILER_ID:Clang>:-Wpedantic> $<$<BOOL:${HACKCAD_WARNINGS_AS_ERRORS}>:/WX>)
else()
    target_compile_options(hackcad_warnings INTERFACE
        -Wall -Wextra -Wpedantic $<$<BOOL:${HACKCAD_WARNINGS_AS_ERRORS}>:-Werror>)
endif()
