# How tests are registered, so that every one gets its label (R-APP-902).
include(GoogleTest)

# Every GoogleTest case of the program becomes one ctest case labelled `core`.
function(hackcad_add_core_tests target)
    target_link_libraries(${target} PRIVATE GTest::gtest_main)
    gtest_discover_tests(${target} PROPERTIES LABELS core)
endfunction()

# A Qt Test program: one ctest case labelled `shell`, run without a display.
function(hackcad_add_shell_test target)
    target_link_libraries(${target} PRIVATE Qt6::Test)
    set_target_properties(${target} PROPERTIES AUTOMOC ON)
    add_test(NAME shell.${target} COMMAND ${target})
    set_tests_properties(shell.${target} PROPERTIES LABELS shell ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

# A Python check of the build itself, labelled `build`; what follows the script is its environment.
function(hackcad_add_build_test name script)
    add_test(NAME ${name} COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/${script}")
    set_tests_properties(${name} PROPERTIES LABELS build ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1;${ARGN}")
endfunction()
