# The scripted tutorial steps (A-TEST-1, R-APP-906, R-APP-907): one ctest case per step, labelled `acceptance`.
add_library(acceptance_harness STATIC harness/driver.cpp harness/driver.h harness/pictures.cpp harness/pictures.h
    harness/steps.cpp harness/steps.h tutorials/s2.cpp tutorials/s7.cpp tutorials/s8.cpp tutorials/sample.cpp
    tutorials/tutorials.cpp tutorials/tutorials.h)
target_link_libraries(acceptance_harness PUBLIC hackcad_shell Qt6::Test PRIVATE hackcad_warnings)

# Every scripted step, in the order of tutorials.cpp; harness_test checks that this list is complete.
set(acceptance_steps S2.01 S7.01 S8.01 Sample.01 Sample.02)

add_executable(acceptance_test acceptance_test.cpp)
target_compile_definitions(acceptance_test PRIVATE "HACKCAD_ACCEPTANCE_OUTPUT=\"${CMAKE_BINARY_DIR}/acceptance\""
    "HACKCAD_BASELINES=\"${CMAKE_CURRENT_SOURCE_DIR}/baselines\"")
target_link_libraries(acceptance_test PRIVATE acceptance_harness hackcad_warnings)
set_target_properties(acceptance_test PROPERTIES AUTOMOC ON)
foreach(step IN LISTS acceptance_steps)
    add_test(NAME acceptance.${step} COMMAND acceptance_test step:${step})
    hackcad_set_shell_environment(acceptance.${step} "QT_SCALE_FACTOR=1")
    # The steps share the output folder, and the next one opens what the one before saved.
    set_tests_properties(acceptance.${step} PROPERTIES LABELS acceptance RUN_SERIAL ON)
endforeach()
set_tests_properties(acceptance.Sample.02 PROPERTIES DEPENDS acceptance.Sample.01)

add_executable(acceptance_harness_test harness_test.cpp)
list(JOIN acceptance_steps "," steps)
target_compile_definitions(acceptance_harness_test PRIVATE "HACKCAD_ACCEPTANCE_STEPS=\"${steps}\"")
target_link_libraries(acceptance_harness_test PRIVATE acceptance_harness hackcad_warnings)
hackcad_add_shell_test(acceptance_harness_test)
hackcad_set_shell_environment(shell.acceptance_harness_test "QT_SCALE_FACTOR=1")
set_tests_properties(shell.acceptance_harness_test PROPERTIES RUN_SERIAL ON)
