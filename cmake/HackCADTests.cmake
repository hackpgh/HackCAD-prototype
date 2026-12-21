# How tests are registered, so that every one gets its label (R-APP-902).
include(GoogleTest)
include("${CMAKE_CURRENT_LIST_DIR}/HackCADAlone.cmake")

# hackcad_program_options(<target>): on WebAssembly (R-APP-908), a program that runs under Node with the files of
# this computer, main() on a thread of its own so that the threads it starts can begin, and its exit code as Node's.
function(hackcad_program_options target)
    if(EMSCRIPTEN)
        target_link_options(${target} PRIVATE -sPROXY_TO_PTHREAD=1 -sNODERAWFS=1 -sEXIT_RUNTIME=1)
    endif()
endfunction()

# Every GoogleTest case of the program becomes one ctest case labelled `core`.
# DISCOVERY_TIMEOUT: CMake starts the program once at build time to list its cases (5 s by default); the first start in
# the iPadOS simulator on GitHub's Mac takes longer (#12). One value for all presets: it only limits, it never delays.
function(hackcad_add_core_tests target)
    target_link_libraries(${target} PRIVATE GTest::gtest_main)
    hackcad_program_options(${target})
    gtest_discover_tests(${target} PROPERTIES LABELS core DISCOVERY_TIMEOUT 120)
    hackcad_note_test_program(${target})
endfunction()

# --- Side by side: which tests run alone (cmake/HackCADAlone.cmake).

# Remembers the sources of a test program, for hackcad_isolate_tests() and build.isolation.
function(hackcad_note_test_program target)
    get_target_property(sources ${target} SOURCES)
    set(files "")
    foreach(source IN LISTS sources)
        if(source MATCHES "\\.cpp$" AND NOT source MATCHES "\\$<") # headers are found by the includes
            get_filename_component(source "${source}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
            list(APPEND files "${source}")
        endif()
    endforeach()
    get_property(programs GLOBAL PROPERTY HACKCAD_TEST_PROGRAMS)
    if(NOT target IN_LIST programs)
        set_property(GLOBAL APPEND PROPERTY HACKCAD_TEST_PROGRAMS ${target})
    endif()
    set_property(GLOBAL PROPERTY HACKCAD_TEST_SOURCES_${target} "${files}")
endfunction()

# Gives the tests of this folder what they need to be alone; to be called after the last of them. A shell test is a program, and
# has the program's name in its own. The cases of a GoogleTest program are only known once it is built, so a script that ctest
# reads after them finds their names in the sources.
function(hackcad_isolate_tests)
    get_property(programs GLOBAL PROPERTY HACKCAD_TEST_PROGRAMS)
    get_property(tests DIRECTORY PROPERTY TESTS)
    set(record "")
    set(core "")
    foreach(program IN LISTS programs)
        get_property(files GLOBAL PROPERTY HACKCAD_TEST_SOURCES_${program})
        string(APPEND record "${program};${files}\n")
        get_property(sharded GLOBAL PROPERTY HACKCAD_SHARDED_${program})
        if(sharded) # hackcad_add_sharded_test() says how each of them runs
            continue()
        endif()
        if(NOT TEST shell.${program})
            list(APPEND core ${files})
            continue()
        endif()
        hackcad_test_sources(files ${files})
        hackcad_sources_match(alone "${HACKCAD_TIMES}|${HACKCAD_DRAWS}|${HACKCAD_SHARES}" ${files})
        hackcad_sources_match(draws "${HACKCAD_DRAWS}" ${files})
        foreach(test IN LISTS tests)
            if(alone AND test MATCHES "^shell\\.${program}(_|$)")
                set_tests_properties(${test} PROPERTIES RUN_SERIAL ON)
                if(draws) # on a computer without a graphics device
                    set_tests_properties(${test} PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP   : [A-Za-z]*::initTestCase")
                endif()
            endif()
        endforeach()
    endforeach()
    file(WRITE "${CMAKE_BINARY_DIR}/tests/test_programs.txt" "${record}")
    configure_file("${PROJECT_SOURCE_DIR}/cmake/IsolateCoreTests.cmake.in" "${CMAKE_BINARY_DIR}/tests/isolate_core_tests.cmake" @ONLY)
    set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES "${CMAKE_BINARY_DIR}/tests/isolate_core_tests.cmake")
endfunction()

# A Qt Test program: one ctest case labelled `shell`, run without a display.
function(hackcad_add_shell_test target)
    target_link_libraries(${target} PRIVATE Qt6::Test)
    set_target_properties(${target} PROPERTIES AUTOMOC ON)
    hackcad_note_test_program(${target})
    add_test(NAME shell.${target} COMMAND ${target})
    hackcad_set_shell_environment(shell.${target})
endfunction()

# The label and the environment of a test that opens windows; what follows the name is added to the environment.
function(hackcad_set_shell_environment test)
    set(environment "QT_QPA_PLATFORM=offscreen")
    if(WIN32)
        # Without a display Qt does not look for Windows' fonts itself, and all text would be boxes.
        file(TO_CMAKE_PATH "$ENV{SystemRoot}/Fonts" fonts)
        list(APPEND environment "QT_QPA_FONTDIR=${fonts}")
        # Without a console Qt gives a test's output to a debugger, and ctest would show nothing, not even why it failed.
        list(APPEND environment "QT_FORCE_STDERR_LOGGING=1")
    endif()
    if(WIN32 AND HACKCAD_QT_FROM STREQUAL "vcpkg")
        # vcpkg copies Qt's DLLs beside the program, and Qt then looks for its plugins there too.
        list(APPEND environment
            "QT_PLUGIN_PATH=${QT6_INSTALL_PREFIX}/$<$<CONFIG:Debug>:debug/>${QT6_INSTALL_PLUGINS}")
    endif()
    list(APPEND environment ${ARGN}) # the last one counts
    set_tests_properties(${test} PROPERTIES LABELS shell ENVIRONMENT "${environment}")
endfunction()

# hackcad_add_sharded_test(<name> <target> ROWS <function> [OTHERS <function>...] [ENVIRONMENT <variable>...] [BEFORE <fixture>])
# A program that looks at every screen, as several tests: the rows of <function> that draw the model in four, the plain ones in
# two, and the rest of the program, or only the functions after OTHERS, in <name>.others. The rows are dealt out by their position
# (tests/shell/shard.h), so a new screen or function changes nothing here; build.shards checks that every row is in one of them.
# The shards that draw take turns with the graphics device, beside the tests that do not draw.
function(hackcad_add_sharded_test name target)
    cmake_parse_arguments(PARSE_ARGV 2 arg "" "ROWS;BEFORE" "OTHERS;ENVIRONMENT")
    target_link_libraries(${target} PRIVATE Qt6::Test)
    set_target_properties(${target} PROPERTIES AUTOMOC ON)
    hackcad_note_test_program(${target})
    set_property(GLOBAL PROPERTY HACKCAD_SHARDED_${target} TRUE)
    set(tests ${name}.others)
    foreach(share IN ITEMS "graphics 4" "plain 2")
        separate_arguments(share)
        list(GET share 0 kind)
        list(GET share 1 of)
        foreach(which RANGE 1 ${of})
            set(test ${name}.${kind}_${which}_of_${of})
            add_test(NAME ${test} COMMAND ${target} ${arg_ROWS})
            hackcad_set_shell_environment(${test} ${arg_ENVIRONMENT} "HACKCAD_TEST_SHARD=${kind} ${which}/${of}")
            if(kind STREQUAL "graphics")
                set_tests_properties(${test} PROPERTIES RESOURCE_LOCK graphics)
            endif()
            list(APPEND tests ${test})
        endforeach()
    endforeach()
    add_test(NAME ${name}.others COMMAND ${target} ${arg_OTHERS})
    hackcad_set_shell_environment(${name}.others ${arg_ENVIRONMENT} "HACKCAD_TEST_SHARD=others")
    set_tests_properties(${name}.others PROPERTIES RUN_SERIAL ON) # whatever a program does besides, also what goes by the clock
    if(arg_BEFORE)
        set_tests_properties(${tests} PROPERTIES FIXTURES_REQUIRED ${arg_BEFORE})
    endif()
endfunction()

# A Python check of the build itself, labelled `build`; what follows the script is its environment.
function(hackcad_add_build_test name script)
    add_test(NAME ${name} COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/${script}")
    set_tests_properties(${name} PROPERTIES LABELS build ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1;PYTHONUTF8=1;${ARGN}")
endfunction()
