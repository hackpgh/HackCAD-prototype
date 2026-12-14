# Two ways to build the core for inspection (R-APP-905). They change HackCAD's own C++ code, not the libraries and
# not the one C file, whose compiler may be another.
option(HACKCAD_SANITIZE "Stop the program at memory errors and undefined behaviour" OFF)
option(HACKCAD_COVERAGE "Record which lines run, for tools/coverage_report.py" OFF)

if(HACKCAD_SANITIZE OR HACKCAD_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR MSVC)
        message(FATAL_ERROR "HACKCAD_SANITIZE and HACKCAD_COVERAGE need Clang on macOS or Linux, "
            "not ${CMAKE_CXX_COMPILER_ID}. Add -DCMAKE_CXX_COMPILER=clang++ in a new build folder.")
    endif()
endif()

if(HACKCAD_SANITIZE)
    # Without -fno-sanitize-recover, undefined behaviour is printed but the test still passes.
    set(flags -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:${flags}>")
    add_link_options(-fsanitize=address,undefined)
endif()
if(HACKCAD_COVERAGE)
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:-fprofile-instr-generate;-fcoverage-mapping>")
    add_link_options(-fprofile-instr-generate)
endif()
