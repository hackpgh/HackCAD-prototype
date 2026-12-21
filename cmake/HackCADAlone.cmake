# Tests side by side (tools/run_tests.py, or ctest -j). A test runs alone when its source, or a header of the tests that it includes,
# does one of these: measures or waits a time, which work beside it would lengthen; draws with the graphics device; or uses the
# folders of Qt's test mode, which all programs share. That is read from the sources, so a new test is in no list. build.isolation
# checks that it holds for every test there is.
set(HACKCAD_TIMES "steady_clock|QElapsedTimer|sleep_for")
set(HACKCAD_DRAWS "missingGraphics\\(")
set(HACKCAD_SHARES "setTestModeEnabled")

# hackcad_test_sources(<out> <file>...): the files, and the headers beside them that they include, one through another.
function(hackcad_test_sources out)
    set(all "")
    set(next ${ARGN})
    while(next)
        list(POP_FRONT next file)
        if(file IN_LIST all OR NOT EXISTS "${file}")
            continue()
        endif()
        list(APPEND all "${file}")
        get_filename_component(folder "${file}" DIRECTORY)
        file(STRINGS "${file}" lines REGEX "^#include \"")
        foreach(line IN LISTS lines)
            string(REGEX REPLACE "^#include \"([^\"]+)\".*" "\\1" header "${line}")
            get_filename_component(header "${header}" ABSOLUTE BASE_DIR "${folder}")
            list(APPEND next "${header}")
        endforeach()
    endwhile()
    set(${out} "${all}" PARENT_SCOPE)
endfunction()

# hackcad_sources_match(<out> <regex> <file>...): whether one of the files has a match.
function(hackcad_sources_match out regex)
    set(${out} FALSE PARENT_SCOPE)
    foreach(file IN LISTS ARGN)
        file(STRINGS "${file}" found REGEX "${regex}" LIMIT_COUNT 1)
        if(found)
            set(${out} TRUE PARENT_SCOPE)
            return()
        endif()
    endforeach()
endfunction()
