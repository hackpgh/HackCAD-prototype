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

# clang-tidy for the test `lint` (#185): from the PATH first, then from Homebrew's LLVM, which is not on the PATH
# (keg-only). Ubuntu names it after its version: the one of the compiler comes first. A tool of the build computer,
# never linked.
set(tidy_hints "")
find_program(HACKCAD_BREW brew)
mark_as_advanced(HACKCAD_BREW)
if(HACKCAD_BREW)
    execute_process(COMMAND "${HACKCAD_BREW}" --prefix llvm OUTPUT_VARIABLE tidy_llvm
        OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE tidy_failed ERROR_QUIET)
    if(NOT tidy_failed AND tidy_llvm)
        list(APPEND tidy_hints "${tidy_llvm}/bin")
    endif()
endif()
string(REGEX MATCH "^[0-9]+" tidy_major "${CMAKE_CXX_COMPILER_VERSION}")
find_program(HACKCAD_CLANG_TIDY NAMES clang-tidy-${tidy_major} clang-tidy PATHS ${tidy_hints} # PATHS: after the PATH
    DOC "clang-tidy for the test lint; without it the test is skipped")
