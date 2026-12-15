# How tests are registered, so that every one gets its label (R-APP-902).
include(GoogleTest)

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
endfunction()

# A Qt Test program: one ctest case labelled `shell`, run without a display.
function(hackcad_add_shell_test target)
    target_link_libraries(${target} PRIVATE Qt6::Test)
    set_target_properties(${target} PROPERTIES AUTOMOC ON)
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

# A Python check of the build itself, labelled `build`; what follows the script is its environment.
function(hackcad_add_build_test name script)
    add_test(NAME ${name} COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/${script}")
    set_tests_properties(${name} PROPERTIES LABELS build ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1;PYTHONUTF8=1;${ARGN}")
endfunction()
