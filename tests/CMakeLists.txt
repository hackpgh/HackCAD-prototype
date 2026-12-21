include("${PROJECT_SOURCE_DIR}/cmake/HackCADTests.cmake")

# --- core: GoogleTest, no Qt, no display
# A program that core_tests kills, to see what a crash leaves behind.
add_executable(crash_child core/crash_child.cpp core/damage.h)
target_include_directories(crash_child PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(crash_child PRIVATE hackcad_core hackcad_warnings)

add_executable(core_tests core/attach_test.cpp core/document_events_test.cpp core/document_log_test.cpp core/document_walk_test.cpp
    core/document_work.h core/walks/all.h core/walks/attach.h core/walks/extrude.h core/walks/history.h core/walks/holes.h core/walks/params.h core/walks/patterns.h core/walks/project.h core/walks/sketch.h core/walks/walk.h
    core/eval_cache_test.cpp core/eval_fixtures.h core/eval_test.cpp core/eval_worker_test.cpp core/extrude_test.cpp core/files_test.cpp core/hc_api_test.cpp
    core/hc_contract.c core/json_test.cpp core/kernel_guard_test.cpp core/kernel_test.cpp core/libraries_test.cpp core/push_pull_test.cpp core/rename_test.cpp core/revolve_test.cpp core/thread_test.cpp core/hole_test.cpp core/fillet_test.cpp core/shell_test.cpp core/split_test.cpp core/edge_profile_test.cpp core/fit_test.cpp core/condition_test.cpp core/draft_test.cpp core/pattern_test.cpp core/mirror_test.cpp core/pattern_work.h core/solids.h core/sweep_test.cpp core/loft_test.cpp core/measure_test.cpp core/measure_view_test.cpp core/shapes_test.cpp core/history_test.cpp core/step_export_test.cpp core/step_file_test.cpp core/step_text.h core/mesh_file_test.cpp core/mesh_text.h core/step_shapes_test.cpp core/face_steps_test.cpp
    core/model_test.cpp core/named_features_test.cpp core/params_deep_test.cpp core/params_scopes_test.cpp core/params_sets_test.cpp core/params_sizes_test.cpp
    core/params_sources_test.cpp core/params_test.cpp core/params_uses_test.cpp core/preview_test.cpp core/preview_work.h core/printers_test.cpp core/bed_check_test.cpp core/export_test.cpp core/import_test.cpp core/import_work.h core/kept_shape_test.cpp core/damage.h core/stl_reader.h core/process.cpp
    core/profiles_test.cpp core/repair_test.cpp core/broken_links.h core/command_work.h core/examples/all.h core/examples/attach.h core/examples/example.h
    core/examples/exchange.h core/examples/extrude.h core/examples/history.h core/examples/holes.h core/examples/measure.h core/examples/params.h core/examples/patterns.h core/examples/print.h core/examples/project.h core/examples/sketch.h core/examples/start.h core/projection_test.cpp core/query_test.cpp core/schema_test.cpp core/session_test.cpp
    core/sketch_dimension_test.cpp core/sketch_drag_test.cpp core/sketch_free_test.cpp core/sketch_freedom_test.cpp core/sketch_regions_test.cpp core/sketch_rules_test.cpp core/sketch_clash_test.cpp
    core/clash_wishes.h core/sketch_clash_wishes_test.cpp
    core/sketch_corners_test.cpp core/sketch_place_test.cpp core/sketch_fillet_test.cpp core/sketch_ids_test.cpp core/sketch_mirror_test.cpp core/sketch_offset_test.cpp core/sketch_origin_test.cpp
    core/sketch_spline_test.cpp core/sketch_trim_test.cpp
    core/sketch_commands_test.cpp core/sketch_polygon_test.cpp core/sketch_shapes_test.cpp core/sketch_solve_test.cpp core/sketch_suggest_test.cpp core/small_stack.cpp core/title_test.cpp
    core/units_test.cpp core/zip_test.cpp)
add_dependencies(core_tests crash_child)
target_compile_definitions(core_tests PRIVATE
    "HACKCAD_CRASH_CHILD=\"$<TARGET_FILE:crash_child>\""
    "HACKCAD_DATA=\"${PROJECT_SOURCE_DIR}/data\""
    "HACKCAD_SAMPLES=\"${CMAKE_CURRENT_SOURCE_DIR}/core/samples\""
    "HACKCAD_SCHEMA_FILE=\"${PROJECT_SOURCE_DIR}/include/hackcad/hc_schema.json\"")
target_include_directories(core_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(core_tests PRIVATE hackcad_core hackcad_warnings Eigen3::Eigen TKPrim TKTopAlgo)
hackcad_add_core_tests(core_tests)

# Names of faces and edges, with steps that HackCAD does not have yet, and the corpus of models that they are tried on
# (R-HIST-004 to R-HIST-007). How to add a model: tests/naming/models.cpp.
add_executable(naming_tests naming/corpus.cpp naming/corpus.h naming/corpus_test.cpp naming/export_test.cpp naming/models.cpp naming/names_test.cpp naming/resolver_test.cpp naming/steps.cpp naming/steps.h)
target_compile_definitions(naming_tests PRIVATE "HACKCAD_CORPUS=\"${CMAKE_CURRENT_SOURCE_DIR}/naming\"")
target_include_directories(naming_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(naming_tests PRIVATE hackcad_core hackcad_warnings)
hackcad_add_core_tests(naming_tests)

# All 440 random wishes of core/clash_wishes.h, one line each, with how long the card and all its ways take, and every way out
# chosen (#177, #191); built with the tests, run by hand: about 150 s. The same checks run in ctest as clash_wishes.all_440 when
# HACKCAD_LONG_TESTS=1 is set, and on the first four wishes of each sketch always.
add_executable(sketch_clash_wishes core/sketch_clash_wishes.cpp core/clash_wishes.h core/timing.h)
target_include_directories(sketch_clash_wishes PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(sketch_clash_wishes PRIVATE hackcad_core hackcad_warnings)

# The benchmarks, each a program of its own so that nothing else runs beside it in the same process: a drag step of a
# 200-entity sketch (R-SKT-004), a part of 50 steps rebuilt (R-HIST-001) and the ghost of a step (R-FEAT-008). A build
# with sanitizers or without optimisation runs them but does not time them. Each writes its medians into
# build/<preset>/benchmarks, which tools/benchmarks.py compares with the version before (R-APP-909).
foreach(benchmark sketch rebuild preview)
    add_executable(${benchmark}_benchmark benchmarks/${benchmark}_benchmark_test.cpp benchmarks/record.h)
    target_compile_definitions(${benchmark}_benchmark PRIVATE "HACKCAD_BENCHMARK_FOLDER=\"${PROJECT_BINARY_DIR}/benchmarks\"")
    target_include_directories(${benchmark}_benchmark PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(${benchmark}_benchmark PRIVATE hackcad_core hackcad_warnings GTest::gtest_main)
    hackcad_program_options(${benchmark}_benchmark)
    gtest_discover_tests(${benchmark}_benchmark PROPERTIES LABELS core DISCOVERY_TIMEOUT 120)
endforeach()

# The camera and the search of the 3D view, which need neither Qt nor a graphics device.
add_executable(scene_tests render/camera_test.cpp render/drawing_test.cpp render/ghosts_test.cpp render/scene_test.cpp render/section_test.cpp)
target_include_directories(scene_tests PRIVATE "${PROJECT_SOURCE_DIR}/src") # ghosts_test makes its shapes with the kernel
target_link_libraries(scene_tests PRIVATE hackcad_scene hackcad_core hackcad_warnings)
hackcad_add_core_tests(scene_tests)

# The text of a problem report.
add_executable(report_tests report/report_test.cpp)
target_link_libraries(report_tests PRIVATE hackcad_report hackcad_warnings)
hackcad_add_core_tests(report_tests)

# --- shell: Qt Test
if(HACKCAD_BUILD_SHELL)
    add_executable(start_window_test shell/start_window_test.cpp)
    target_link_libraries(start_window_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(start_window_test)
    add_executable(edit_menu_test shell/edit_menu_test.cpp)
    target_link_libraries(edit_menu_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(edit_menu_test)
    add_executable(recovery_test shell/recovery_test.cpp)
    target_link_libraries(recovery_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(recovery_test)
    add_executable(length_field_test shell/length_field_test.cpp)
    target_link_libraries(length_field_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(length_field_test)
    foreach(test IN ITEMS value_field_test new_parameter_test delete_parameter_test parameters_panel_test parameters_edit_test paste_parameters_test)
        add_executable(${test} shell/left_behind.h shell/${test}.cpp)
        target_link_libraries(${test} PRIVATE hackcad_shell hackcad_warnings)
        hackcad_add_shell_test(${test})
    endforeach()
    add_executable(settings_test shell/settings_test.cpp)
    target_link_libraries(settings_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(settings_test)
    add_executable(project_files_test shell/dialogs.h shell/project_files_test.cpp)
    target_compile_definitions(project_files_test PRIVATE "HACKCAD_SAMPLES=\"${CMAKE_CURRENT_SOURCE_DIR}/shell/files\"")
    target_link_libraries(project_files_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(project_files_test)
    add_executable(start_screen_test shell/start_screen_test.cpp)
    target_link_libraries(start_screen_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(start_screen_test)
    add_executable(workspaces_test shell/model.h shell/workspaces_test.cpp)
    target_link_libraries(workspaces_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(workspaces_test)
    add_executable(timeline_test shell/model.h shell/timeline_test.cpp)
    target_link_libraries(timeline_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(timeline_test)
    add_executable(tool_bar_test shell/model.h shell/tool_bar_test.cpp)
    target_link_libraries(tool_bar_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(tool_bar_test)
    add_test(NAME shell.tool_bar_test_at_200_percent COMMAND tool_bar_test)
    hackcad_set_shell_environment(shell.tool_bar_test_at_200_percent "QT_SCALE_FACTOR=2")
    # On the Mac, letters about as wide as Linux's, where the words of the picture toggle took the room of the tools (#38).
    if(APPLE) # the Mac's letters made as wide as Linux's; on Linux they are already
        add_test(NAME shell.tool_bar_test_with_wide_letters COMMAND tool_bar_test theBarGrowsWithItsFont unusableToolsAreReadable)
        hackcad_set_shell_environment(shell.tool_bar_test_with_wide_letters "HACKCAD_TEST_LETTERS=112")
    endif()
    add_executable(picture_toolbar_test shell/model.h shell/picture_toolbar_test.cpp)
    target_link_libraries(picture_toolbar_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(picture_toolbar_test)
    add_test(NAME shell.picture_toolbar_test_at_200_percent COMMAND picture_toolbar_test)
    hackcad_set_shell_environment(shell.picture_toolbar_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(common_tools_test shell/model.h shell/common_tools_test.cpp)
    target_link_libraries(common_tools_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(common_tools_test)
    add_test(NAME shell.common_tools_test_at_200_percent COMMAND common_tools_test)
    hackcad_set_shell_environment(shell.common_tools_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(sketch_tools_test shell/model.h shell/app_window.h shell/sketch_tools_test.cpp)
    target_link_libraries(sketch_tools_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(sketch_tools_test)
    add_executable(tool_groups_test shell/model.h shell/tool_groups_test.cpp)
    target_link_libraries(tool_groups_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(tool_groups_test)
    add_test(NAME shell.tool_groups_test_at_200_percent COMMAND tool_groups_test)
    hackcad_set_shell_environment(shell.tool_groups_test_at_200_percent "QT_SCALE_FACTOR=2")
    if(APPLE) # the Mac's letters made as wide as Linux's; on Linux they are already
        add_test(NAME shell.tool_groups_test_with_wide_letters COMMAND tool_groups_test onlyOneGroup everyWidthAndFont aClickOpensTheGroup)
        hackcad_set_shell_environment(shell.tool_groups_test_with_wide_letters "HACKCAD_TEST_LETTERS=112")
    endif()
    add_executable(type_change_test shell/model.h shell/type_change_test.cpp)
    target_link_libraries(type_change_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(type_change_test)
    add_executable(command_search_test shell/model.h shell/command_search_test.cpp)
    target_link_libraries(command_search_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(command_search_test)
    add_executable(member_profile_test shell/model.h shell/member_profile_test.cpp)
    target_link_libraries(member_profile_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(member_profile_test)
    add_executable(printer_test shell/dialogs.h shell/printer_test.cpp)
    target_include_directories(printer_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(printer_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(printer_test)
    add_executable(export_dialog_test shell/dialogs.h shell/imported.h shell/model.h shell/export_dialog_test.cpp)
    target_include_directories(export_dialog_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(export_dialog_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(export_dialog_test)
    add_executable(import_dialog_test shell/dialogs.h shell/imported.h shell/import_dialog_test.cpp)
    add_dependencies(import_dialog_test HackCAD) # which reads the files in a process of its own
    target_compile_definitions(import_dialog_test PRIVATE "HACKCAD_APP=\"$<TARGET_FILE:HackCAD>\"")
    target_include_directories(import_dialog_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(import_dialog_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(import_dialog_test)
    add_executable(status_bar_test shell/model.h shell/status_bar_test.cpp)
    target_link_libraries(status_bar_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(status_bar_test)
    add_executable(closing_test shell/left_behind.h shell/closing_test.cpp)
    target_link_libraries(closing_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(closing_test)
    # These hold the evaluator inside the core still, so they see its headers.
    add_executable(rebuild_test shell/graphics.h shell/viewport_fixture.h shell/left_behind.h core/eval_fixtures.h shell/rebuild_test.cpp)
    target_include_directories(rebuild_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(rebuild_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(rebuild_test)
    add_executable(latest_job_test shell/latest_job_test.cpp)
    target_link_libraries(latest_job_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(latest_job_test)
    add_executable(view_layer_test shell/view_layer_test.cpp)
    target_link_libraries(view_layer_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(view_layer_test)
    add_executable(frame_texts_test shell/model.h shell/viewport_fixture.h shell/frame_texts_test.cpp)
    target_link_libraries(frame_texts_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(frame_texts_test)
add_executable(workspace_modes_test shell/model.h shell/viewport_fixture.h shell/workspace_modes_test.cpp)
target_link_libraries(workspace_modes_test PRIVATE hackcad_shell hackcad_warnings)
hackcad_add_shell_test(workspace_modes_test)
add_executable(focus_order_test shell/model.h shell/viewport_fixture.h shell/focus_order_test.cpp)
target_link_libraries(focus_order_test PRIVATE hackcad_shell hackcad_warnings)
hackcad_add_shell_test(focus_order_test)
    # The 3D view, drawn into pictures. Skipped, and not passed, on a computer without a graphics device; see tests/shell/graphics.h.
    add_executable(viewport_render_test shell/graphics.h shell/viewport_fixture.h shell/viewport_render_test.cpp)
    target_link_libraries(viewport_render_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_render_test)
    add_test(NAME shell.viewport_render_test_at_200_percent COMMAND viewport_render_test followsTheSize linesAreAsSharpAsTheScreen drawsABox)
    hackcad_set_shell_environment(shell.viewport_render_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_camera_test shell/graphics.h shell/viewport_fixture.h shell/viewport_camera_test.cpp)
    target_link_libraries(viewport_camera_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_camera_test)
    add_executable(viewport_step_framing_test shell/graphics.h shell/viewport_fixture.h shell/waiting.h shell/viewport_step_framing_test.cpp)
    target_link_libraries(viewport_step_framing_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_step_framing_test)
    add_executable(viewport_pick_test shell/graphics.h shell/viewport_fixture.h shell/viewport_pick_test.cpp)
    target_link_libraries(viewport_pick_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_pick_test)
    add_executable(viewport_step_edit_test shell/graphics.h shell/viewport_fixture.h shell/viewport_step_edit_test.cpp)
    target_link_libraries(viewport_step_edit_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_step_edit_test)
    add_test(NAME shell.viewport_step_edit_test_at_200_percent COMMAND viewport_step_edit_test)
    hackcad_set_shell_environment(shell.viewport_step_edit_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_used_by_test shell/graphics.h shell/viewport_fixture.h shell/viewport_used_by_test.cpp)
    target_link_libraries(viewport_used_by_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_used_by_test)
    add_test(NAME shell.viewport_used_by_test_at_200_percent COMMAND viewport_used_by_test)
    hackcad_set_shell_environment(shell.viewport_used_by_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_final_result_test shell/graphics.h shell/viewport_fixture.h core/eval_fixtures.h shell/viewport_final_result_test.cpp)
    target_include_directories(viewport_final_result_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(viewport_final_result_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(viewport_final_result_test)
    add_test(NAME shell.viewport_final_result_test_at_200_percent COMMAND viewport_final_result_test)
    hackcad_set_shell_environment(shell.viewport_final_result_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_extrude_test shell/graphics.h shell/viewport_fixture.h shell/dialogs.h shell/viewport_extrude_test.cpp)
    target_link_libraries(viewport_extrude_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_extrude_test)
    add_test(NAME shell.viewport_extrude_test_at_200_percent COMMAND viewport_extrude_test)
    hackcad_set_shell_environment(shell.viewport_extrude_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_ghost_test shell/graphics.h shell/viewport_fixture.h shell/viewport_ghost_test.cpp)
    target_link_libraries(viewport_ghost_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_ghost_test)
    add_test(NAME shell.viewport_ghost_test_at_200_percent COMMAND viewport_ghost_test)
    hackcad_set_shell_environment(shell.viewport_ghost_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_measure_test shell/graphics.h shell/viewport_fixture.h shell/viewport_measure_test.cpp)
    target_link_libraries(viewport_measure_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_measure_test)
    add_test(NAME shell.viewport_measure_test_at_200_percent COMMAND viewport_measure_test)
    hackcad_set_shell_environment(shell.viewport_measure_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_import_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/imported.h shell/viewport_import_test.cpp)
    target_link_libraries(viewport_import_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_import_test)
    add_test(NAME shell.viewport_import_test_at_200_percent COMMAND viewport_import_test)
    hackcad_set_shell_environment(shell.viewport_import_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_fillet_test shell/graphics.h shell/viewport_fixture.h shell/viewport_fillet_test.cpp)
    target_link_libraries(viewport_fillet_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_fillet_test)
    add_test(NAME shell.viewport_fillet_test_at_200_percent COMMAND viewport_fillet_test)
    hackcad_set_shell_environment(shell.viewport_fillet_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_edge_profile_test shell/graphics.h shell/viewport_fixture.h shell/viewport_edge_profile_test.cpp)
    target_link_libraries(viewport_edge_profile_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_edge_profile_test)
    add_test(NAME shell.viewport_edge_profile_test_at_200_percent COMMAND viewport_edge_profile_test)
    hackcad_set_shell_environment(shell.viewport_edge_profile_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_shell_test shell/graphics.h shell/viewport_fixture.h shell/viewport_shell_test.cpp)
    target_link_libraries(viewport_shell_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_shell_test)
    add_test(NAME shell.viewport_shell_test_at_200_percent COMMAND viewport_shell_test)
    hackcad_set_shell_environment(shell.viewport_shell_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_split_test shell/graphics.h shell/viewport_fixture.h shell/viewport_split_test.cpp)
    target_link_libraries(viewport_split_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_split_test)
    add_test(NAME shell.viewport_split_test_at_200_percent COMMAND viewport_split_test)
    hackcad_set_shell_environment(shell.viewport_split_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_fit_test shell/graphics.h shell/viewport_fixture.h shell/viewport_fit_test.cpp)
    target_link_libraries(viewport_fit_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_fit_test)
    add_test(NAME shell.viewport_fit_test_at_200_percent COMMAND viewport_fit_test)
    hackcad_set_shell_environment(shell.viewport_fit_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_hole_test shell/graphics.h shell/viewport_fixture.h shell/viewport_hole_test.cpp)
    target_link_libraries(viewport_hole_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_hole_test)
    add_test(NAME shell.viewport_hole_test_at_200_percent COMMAND viewport_hole_test)
    hackcad_set_shell_environment(shell.viewport_hole_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_condition_test shell/graphics.h shell/viewport_fixture.h shell/viewport_condition_test.cpp)
    target_link_libraries(viewport_condition_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_condition_test)
    add_test(NAME shell.viewport_condition_test_at_200_percent COMMAND viewport_condition_test)
    hackcad_set_shell_environment(shell.viewport_condition_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_pattern_test shell/graphics.h shell/viewport_fixture.h shell/viewport_pattern_test.cpp)
    target_link_libraries(viewport_pattern_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_pattern_test)
    add_test(NAME shell.viewport_pattern_test_at_200_percent COMMAND viewport_pattern_test)
    hackcad_set_shell_environment(shell.viewport_pattern_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_shape_test shell/graphics.h shell/viewport_fixture.h shell/viewport_shape_test.cpp)
    target_link_libraries(viewport_shape_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_shape_test)
    add_test(NAME shell.viewport_shape_test_at_200_percent COMMAND viewport_shape_test)
    hackcad_set_shell_environment(shell.viewport_shape_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_buttons_test shell/graphics.h shell/viewport_fixture.h shell/viewport_buttons_test.cpp)
    target_link_libraries(viewport_buttons_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_buttons_test)
    add_executable(viewport_row_test shell/graphics.h shell/viewport_fixture.h shell/viewport_row_test.cpp)
    target_link_libraries(viewport_row_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_row_test)
    add_test(NAME shell.viewport_row_test_at_200_percent COMMAND viewport_row_test framesOnlyWhenNeeded picturesOfWhatTheyStandFor seenOverTheModel)
    hackcad_set_shell_environment(shell.viewport_row_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_sketch_test shell/graphics.h shell/model.h shell/viewport_fixture.h shell/viewport_sketch_test.cpp)
    target_link_libraries(viewport_sketch_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_sketch_test)
    add_executable(viewport_drawing_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/viewport_drawing_test.cpp)
    target_link_libraries(viewport_drawing_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_drawing_test)
    add_executable(viewport_typing_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/dialogs.h shell/viewport_typing_test.cpp)
    target_link_libraries(viewport_typing_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_typing_test)
    add_executable(viewport_edit_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/viewport_edit_test.cpp)
    target_link_libraries(viewport_edit_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_edit_test)
    add_executable(viewport_order_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/viewport_order_test.cpp)
    target_link_libraries(viewport_order_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_order_test)
    add_executable(viewport_rules_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/viewport_rules_test.cpp)
    target_link_libraries(viewport_rules_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_rules_test)
    add_executable(viewport_rule_hover_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/viewport_rule_hover_test.cpp)
    target_link_libraries(viewport_rule_hover_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_rule_hover_test)
    add_test(NAME shell.viewport_rule_hover_test_at_200_percent COMMAND viewport_rule_hover_test aRowLightsItsShapes aGlyphLightsItsRow)
    hackcad_set_shell_environment(shell.viewport_rule_hover_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_sketch_axes_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/plane_sketch_fixture.h shell/waiting.h shell/viewport_sketch_axes_test.cpp)
    target_include_directories(viewport_sketch_axes_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(viewport_sketch_axes_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(viewport_sketch_axes_test)
    add_test(NAME shell.viewport_sketch_axes_test_at_200_percent COMMAND viewport_sketch_axes_test theThreePlanes onAFace fromEverySide everyTheme)
    hackcad_set_shell_environment(shell.viewport_sketch_axes_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_sketch_rulers_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/plane_sketch_fixture.h shell/waiting.h shell/viewport_sketch_rulers_test.cpp)
    target_include_directories(viewport_sketch_rulers_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(viewport_sketch_rulers_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(viewport_sketch_rulers_test)
    add_test(NAME shell.viewport_sketch_rulers_test_at_200_percent COMMAND viewport_sketch_rulers_test valuesOnEachPlane spacingAtEveryZoom underTheShapes)
    hackcad_set_shell_environment(shell.viewport_sketch_rulers_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_sketch_origin_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/dialogs.h shell/dimension_fixture.h shell/plane_sketch_fixture.h shell/waiting.h shell/viewport_sketch_origin_test.cpp)
    target_include_directories(viewport_sketch_origin_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(viewport_sketch_origin_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(viewport_sketch_origin_test)
    add_test(NAME shell.viewport_sketch_origin_test_at_200_percent COMMAND viewport_sketch_origin_test fromTheMenu typed theMark whatCountsFromIt aDimensionToIt)
    hackcad_set_shell_environment(shell.viewport_sketch_origin_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_freedom_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/viewport_freedom_test.cpp)
    target_link_libraries(viewport_freedom_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_freedom_test)
    add_executable(viewport_clash_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/viewport_clash_test.cpp)
    target_link_libraries(viewport_clash_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_clash_test)
    add_test(NAME shell.viewport_clash_test_at_200_percent COMMAND viewport_clash_test aWidthAgainstItsHalves keepNewIsPreviewedAndOneStep besideWhatItIsAbout)
    hackcad_set_shell_environment(shell.viewport_clash_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_dimension_test shell/graphics.h shell/model.h shell/viewport_fixture.h shell/drawn_fixture.h shell/dimension_fixture.h shell/value_form.h shell/viewport_dimension_test.cpp)
    target_link_libraries(viewport_dimension_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_dimension_test)
    add_test(NAME shell.viewport_dimension_test_at_200_percent COMMAND viewport_dimension_test aCircleByRadiusOrDiameter fourAngles aSlotFromItsCentreLine fiveLooks aLabelIsDragged labelsKeepApart)
    hackcad_set_shell_environment(shell.viewport_dimension_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_dimension_once_test shell/graphics.h shell/model.h shell/viewport_fixture.h shell/drawn_fixture.h shell/dimension_fixture.h shell/viewport_dimension_once_test.cpp)
    target_link_libraries(viewport_dimension_once_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_dimension_once_test)
    add_test(NAME shell.viewport_dimension_once_test_at_200_percent COMMAND viewport_dimension_once_test aSizeThatIsThereIsChanged aSizeTheOthersGiveOnlyMeasures)
    hackcad_set_shell_environment(shell.viewport_dimension_once_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(dimension_styles_test shell/graphics.h shell/model.h shell/viewport_fixture.h shell/drawn_fixture.h shell/dimension_fixture.h shell/value_form.h shell/dimension_styles_test.cpp)
    target_link_libraries(dimension_styles_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(dimension_styles_test)
    add_test(NAME shell.dimension_styles_test_at_200_percent COMMAND dimension_styles_test tiersAndExtensionLines theTextStaysLevel aDraggedLabelAndItsLooks)
    hackcad_set_shell_environment(shell.dimension_styles_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_corners_test shell/graphics.h shell/model.h shell/viewport_fixture.h shell/drawn_fixture.h shell/dimension_fixture.h shell/value_form.h shell/viewport_corners_test.cpp)
    target_link_libraries(viewport_corners_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_corners_test)
    add_test(NAME shell.viewport_corners_test_at_200_percent COMMAND viewport_corners_test groupsOnTheMap groupsWithTheBadges tooLargeIsRefused)
    hackcad_set_shell_environment(shell.viewport_corners_test_at_200_percent "QT_SCALE_FACTOR=2")
    # No test: pictures of the tool for people, in the folder that HACKCAD_DIMENSION_PICTURES names.
    add_executable(dimension_pictures shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/dimension_fixture.h shell/value_form.h shell/dimension_pictures.cpp)
    target_link_libraries(dimension_pictures PRIVATE hackcad_shell hackcad_warnings Qt6::Test)
    set_target_properties(dimension_pictures PROPERTIES AUTOMOC ON)
    add_executable(viewport_family_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/viewport_family_test.cpp)
    target_link_libraries(viewport_family_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_family_test)
    add_executable(viewport_polygon_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/dimension_fixture.h shell/viewport_polygon_test.cpp)
    target_link_libraries(viewport_polygon_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_polygon_test)
    add_executable(viewport_names_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/value_form.h shell/viewport_names_test.cpp)
    target_link_libraries(viewport_names_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_names_test)
    add_executable(viewport_project_test shell/graphics.h shell/model.h shell/viewport_fixture.h shell/drawn_fixture.h shell/viewport_project_test.cpp)
    target_link_libraries(viewport_project_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_project_test)
    add_test(NAME shell.viewport_project_test_at_200_percent COMMAND viewport_project_test projectsAnEdge theMotorIsDeleted toldApartWithoutColour)
    hackcad_set_shell_environment(shell.viewport_project_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_bodies_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/waiting.h shell/viewport_bodies_test.cpp)
    target_link_libraries(viewport_bodies_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_bodies_test)
    add_test(NAME shell.viewport_bodies_test_at_200_percent COMMAND viewport_bodies_test theButton onlyTheSketchStays)
    hackcad_set_shell_environment(shell.viewport_bodies_test_at_200_percent "QT_SCALE_FACTOR=2")
    # The label of a sketch drawn in place, read from the picture in each theme over the origin planes (#250); also in a real window.
    add_executable(viewport_label_test shell/graphics.h shell/viewport_fixture.h shell/viewport_label_test.cpp)
    target_link_libraries(viewport_label_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_label_test)
    add_test(NAME shell.viewport_label_test_at_200_percent COMMAND viewport_label_test)
    hackcad_set_shell_environment(shell.viewport_label_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_sketch_place_test shell/graphics.h shell/viewport_fixture.h shell/waiting.h shell/broken_project.h
        core/broken_links.h core/temporary.h shell/viewport_sketch_place_test.cpp)
    target_include_directories(viewport_sketch_place_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(viewport_sketch_place_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(viewport_sketch_place_test)
    add_test(NAME shell.viewport_sketch_place_test_at_200_percent COMMAND viewport_sketch_place_test thePlaneAroundTheShapes shapesAndArrows
        hiddenIsDashed theLabel)
    hackcad_set_shell_environment(shell.viewport_sketch_place_test_at_200_percent "QT_SCALE_FACTOR=2")
    # Renaming in place in the model tree and the Sketches tab, and opening a sketch from them (R-APP-028, R-SKT-038 TC-5).
    add_executable(model_tree_rename_test shell/graphics.h shell/viewport_fixture.h shell/waiting.h shell/model_tree_rename_test.cpp)
    target_link_libraries(model_tree_rename_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(model_tree_rename_test)
    add_executable(viewport_marks_zoom_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/viewport_marks_zoom_test.cpp)
    target_link_libraries(viewport_marks_zoom_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_marks_zoom_test)
    add_test(NAME shell.viewport_marks_zoom_test_at_200_percent COMMAND viewport_marks_zoom_test glyphsOfShortCurvesGiveWay
        shortDimensionsGiveWay noGlyphOverAnother)
    hackcad_set_shell_environment(shell.viewport_marks_zoom_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_named_features_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h shell/viewport_named_features_test.cpp)
    target_link_libraries(viewport_named_features_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_named_features_test)
    add_test(NAME shell.viewport_named_features_test_at_200_percent COMMAND viewport_named_features_test railBeamAndNut hoverSearchAndNothingToShow)
    hackcad_set_shell_environment(shell.viewport_named_features_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_step_views_test shell/graphics.h shell/viewport_fixture.h shell/waiting.h shell/viewport_step_views_test.cpp)
    target_link_libraries(viewport_step_views_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_step_views_test)
    add_test(NAME shell.viewport_step_views_test_at_200_percent COMMAND viewport_step_views_test picturesShareOneCamera failedAndNotBuiltSteps aSketchShowsItsDrawing
        splitView)
    hackcad_set_shell_environment(shell.viewport_step_views_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_rebuild_test shell/graphics.h shell/viewport_fixture.h core/eval_fixtures.h shell/viewport_rebuild_test.cpp)
    target_include_directories(viewport_rebuild_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(viewport_rebuild_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(viewport_rebuild_test)
    add_executable(viewport_repair_test shell/graphics.h shell/viewport_fixture.h shell/broken_project.h core/broken_links.h core/temporary.h
        shell/viewport_repair_test.cpp)
    target_include_directories(viewport_repair_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(viewport_repair_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(viewport_repair_test)
    add_test(NAME shell.viewport_repair_test_at_200_percent COMMAND viewport_repair_test aGuessIsAccepted aFaceIsPickedAgain anEdgeIsPickedAgain
        theViewShowsWhereItWas aCandidateIsOutlined itFits)
    hackcad_set_shell_environment(shell.viewport_repair_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_axes_test shell/graphics.h shell/viewport_fixture.h shell/viewport_axes_test.cpp)
    target_link_libraries(viewport_axes_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_axes_test)
    add_executable(viewport_bottom_test shell/graphics.h shell/viewport_fixture.h shell/drawn_fixture.h core/eval_fixtures.h render/solids.h
        shell/viewport_bottom_test.cpp)
    target_include_directories(viewport_bottom_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(viewport_bottom_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(viewport_bottom_test)
    add_test(NAME shell.viewport_bottom_test_at_200_percent COMMAND viewport_bottom_test labelAndMarksOnlyFromBelow coversNoControl besideTheCard)
    hackcad_set_shell_environment(shell.viewport_bottom_test_at_200_percent "QT_SCALE_FACTOR=2")
    add_executable(viewport_grid_test shell/graphics.h shell/viewport_fixture.h shell/waiting.h shell/viewport_grid_test.cpp)
    target_include_directories(viewport_grid_test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(viewport_grid_test PRIVATE hackcad_shell hackcad_core hackcad_warnings)
    hackcad_add_shell_test(viewport_grid_test)
    add_test(NAME shell.viewport_grid_test_at_200_percent COMMAND viewport_grid_test onTheGroundBehindTheBoard stepsThatStayApart)
    hackcad_set_shell_environment(shell.viewport_grid_test_at_200_percent "QT_SCALE_FACTOR=2")
    # The same in a real window. Not together with others, because it measures times and shares the display.
    add_executable(viewport_window_test shell/graphics.h shell/viewport_window_test.cpp)
    target_link_libraries(viewport_window_test PRIVATE hackcad_shell hackcad_warnings)
    hackcad_add_shell_test(viewport_window_test)
    if(APPLE)
        set(platform cocoa)
    elseif(WIN32)
        set(platform windows)
    else()
        set(platform xcb)
    endif()
    hackcad_set_shell_environment(shell.viewport_window_test "QT_QPA_PLATFORM=${platform}")
    add_test(NAME shell.viewport_label_test_in_window COMMAND viewport_label_test)
    hackcad_set_shell_environment(shell.viewport_label_test_in_window "QT_QPA_PLATFORM=${platform}")
    set_tests_properties(shell.viewport_render_test shell.viewport_render_test_at_200_percent shell.viewport_camera_test shell.viewport_step_framing_test
        shell.viewport_pick_test shell.viewport_buttons_test shell.viewport_row_test shell.viewport_row_test_at_200_percent
        shell.viewport_sketch_test shell.viewport_drawing_test shell.viewport_typing_test shell.viewport_edit_test shell.viewport_order_test shell.viewport_rules_test
        shell.viewport_rule_hover_test shell.viewport_rule_hover_test_at_200_percent
        shell.viewport_sketch_axes_test shell.viewport_sketch_axes_test_at_200_percent
        shell.viewport_sketch_rulers_test shell.viewport_sketch_rulers_test_at_200_percent
        shell.viewport_sketch_origin_test shell.viewport_sketch_origin_test_at_200_percent
        shell.viewport_freedom_test shell.viewport_clash_test shell.viewport_clash_test_at_200_percent shell.viewport_names_test shell.viewport_polygon_test shell.viewport_family_test
        shell.viewport_project_test shell.viewport_project_test_at_200_percent shell.viewport_rebuild_test shell.viewport_axes_test
        shell.viewport_bottom_test shell.viewport_bottom_test_at_200_percent shell.viewport_grid_test shell.viewport_grid_test_at_200_percent
        shell.viewport_repair_test shell.viewport_repair_test_at_200_percent shell.viewport_extrude_test
        shell.viewport_extrude_test_at_200_percent shell.viewport_ghost_test shell.viewport_ghost_test_at_200_percent shell.viewport_import_test shell.viewport_import_test_at_200_percent shell.viewport_fillet_test shell.viewport_fillet_test_at_200_percent shell.viewport_hole_test shell.viewport_hole_test_at_200_percent shell.viewport_shell_test shell.viewport_shell_test_at_200_percent shell.viewport_edge_profile_test shell.viewport_edge_profile_test_at_200_percent shell.viewport_split_test shell.viewport_split_test_at_200_percent shell.viewport_fit_test shell.viewport_fit_test_at_200_percent shell.viewport_pattern_test shell.viewport_pattern_test_at_200_percent shell.viewport_condition_test shell.viewport_condition_test_at_200_percent shell.viewport_measure_test shell.viewport_measure_test_at_200_percent shell.viewport_shape_test shell.viewport_shape_test_at_200_percent shell.viewport_step_views_test shell.viewport_step_views_test_at_200_percent shell.viewport_step_edit_test shell.viewport_step_edit_test_at_200_percent shell.viewport_used_by_test shell.viewport_used_by_test_at_200_percent
        shell.viewport_final_result_test shell.viewport_final_result_test_at_200_percent
        shell.viewport_bodies_test shell.viewport_bodies_test_at_200_percent shell.viewport_sketch_place_test
        shell.viewport_sketch_place_test_at_200_percent shell.model_tree_rename_test shell.viewport_marks_zoom_test shell.viewport_marks_zoom_test_at_200_percent
        shell.viewport_window_test shell.viewport_label_test shell.viewport_label_test_at_200_percent shell.viewport_label_test_in_window PROPERTIES
        RUN_SERIAL ON SKIP_REGULAR_EXPRESSION "SKIP   : (Viewport[A-Za-z]*|ModelTreeRenameTest)::initTestCase")
    # Tester reports, against tests/shell/fake_github.py on 127.0.0.1 with a certificate openssl makes for the run.
    # Skipped only where there is no openssl program (Git for Windows brings one); a server that does not start where
    # the tools are fails them.
    find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
    find_program(HACKCAD_OPENSSL_PROGRAM openssl HINTS "$ENV{ProgramFiles}/Git/usr/bin")
    foreach(test github_sink_test tester_reports_test)
        add_executable(${test} shell/fake_github.h shell/fake_reports.h shell/${test}.cpp)
        target_compile_definitions(${test} PRIVATE "HACKCAD_PYTHON=\"${Python3_EXECUTABLE}\""
            "HACKCAD_OPENSSL=\"${HACKCAD_OPENSSL_PROGRAM}\"" "HACKCAD_HAVE_OPENSSL=$<BOOL:${HACKCAD_OPENSSL_PROGRAM}>"
            "HACKCAD_FAKE_GITHUB=\"${CMAKE_CURRENT_SOURCE_DIR}/shell/fake_github.py\"")
        target_link_libraries(${test} PRIVATE hackcad_shell hackcad_warnings)
        hackcad_add_shell_test(${test})
    endforeach()
    # What each screen needs to be opened is a file of its own in shell/screens/, found here by itself: a new screen adds no line. The
    # files are an object library, whose objects go into each test as they are; from a static library the linker would drop the
    # registrations, which nothing refers to.
    file(GLOB screen_files CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shell/screens/*.cpp")
    add_library(hackcad_screens OBJECT shell/fake_reports.h shell/screen_check.cpp shell/screen_check.h shell/screen_states.cpp
        shell/screen_states.h ${screen_files})
    target_include_directories(hackcad_screens PUBLIC shell PRIVATE "${PROJECT_SOURCE_DIR}/src") # broken_project.h changes a file
    target_link_libraries(hackcad_screens PUBLIC hackcad_shell hackcad_warnings Qt6::Test PRIVATE hackcad_core)
    add_executable(screens_test shell/screens_test.cpp)
    target_compile_definitions(screens_test PRIVATE "HACKCAD_SCREENS=\"${CMAKE_CURRENT_SOURCE_DIR}/shell/screens\""
        "HACKCAD_PICTURES=\"${CMAKE_BINARY_DIR}/screens\"")
    target_link_libraries(screens_test PRIVATE hackcad_screens)
    hackcad_add_shell_test(screens_test)
    # On a screen as large as the smallest one the app is for. The path may not have a colon, so it is one from where the tests run.
    configure_file(shell/screens/smallest_screen.json "${CMAKE_CURRENT_BINARY_DIR}/smallest_screen.json" COPYONLY)
    hackcad_set_shell_environment(shell.screens_test "QT_QPA_PLATFORM=offscreen:configfile=smallest_screen.json")
    # The same screens at every interface scale, live.
    add_executable(appearance_test shell/graphics.h shell/appearance_test.cpp)
    target_compile_definitions(appearance_test PRIVATE "HACKCAD_SCREENS=\"${CMAKE_CURRENT_SOURCE_DIR}/shell/screens\"")
    target_link_libraries(appearance_test PRIVATE hackcad_screens)
    hackcad_add_shell_test(appearance_test)
    hackcad_set_shell_environment(shell.appearance_test "QT_QPA_PLATFORM=offscreen:configfile=smallest_screen.json")
    add_test(NAME shell.appearance_test_with_wide_letters COMMAND appearance_test everyScreen theSameWhicheverWay
        noSizeIsLeftFromTheScaleBefore theTopRowFits)
    hackcad_set_shell_environment(shell.appearance_test_with_wide_letters "QT_QPA_PLATFORM=offscreen:configfile=smallest_screen.json"
        "HACKCAD_TEST_LETTERS=130")
    # The card over the view holds names that people type, beside the widget of the view; with letters this wide the window around it
    # still fits the smallest screen, as the row of the workspace tabs gives way (#189).
    add_test(NAME shell.repair_card_with_wider_letters COMMAND appearance_test "everyScreen:DLG-MODEL-01 "
        "everyScreen:DLG-MODEL-01 matched by likeness" theTopRowFits)
    hackcad_set_shell_environment(shell.repair_card_with_wider_letters "QT_QPA_PLATFORM=offscreen:configfile=smallest_screen.json"
        "HACKCAD_TEST_LETTERS=200")
    # The extrude properties in their narrow panel: the result under the distance wraps beside "To face" and keeps its text, as
    # Linux's wider letters showed (#29). Letters at 130 % on the Mac did not.
    add_test(NAME shell.extrude_panel_with_wider_letters COMMAND appearance_test "everyScreen:SCR-MODEL-05 ")
    hackcad_set_shell_environment(shell.extrude_panel_with_wider_letters "QT_QPA_PLATFORM=offscreen:configfile=smallest_screen.json"
        "HACKCAD_TEST_LETTERS=200")
    # The Split panel with letters twice as wide (#288): its Make list and the clearance did not shrink, so the panel was wider than
    # its place and lay where it was put, not where the layout of the window put it, by whether the size changed while it was open.
    add_test(NAME shell.split_panel_with_wider_letters COMMAND appearance_test "everyScreen:SCR-MODEL-10 enclosure"
        "everyScreen:SCR-MODEL-10 lip")
    hackcad_set_shell_environment(shell.split_panel_with_wider_letters "QT_QPA_PLATFORM=offscreen:configfile=smallest_screen.json"
        "HACKCAD_TEST_LETTERS=200")
    # The conflict card, the parameters panel and the start screen with letters twice as wide, up to 200 % (#219): the button of the
    # other ways wraps its sentence, the tabs of the panel go above the search instead of scrolling, and the tutorial card wraps its
    # lines. The card is checked on its own: the hint bar of the sketch around it (SCR-SKETCH-01) is made to fit such letters apart.
    add_test(NAME shell.three_screens_with_wider_letters COMMAND appearance_test theConflictCardSaysAll "everyScreen:SCR-PARAM-01 "
        "everyScreen:SCR-PARAM-01 uses" "everyScreen:SCR-SHELL-01 " theSameWhicheverWay:SCR-SHELL-01)
    hackcad_set_shell_environment(shell.three_screens_with_wider_letters "QT_QPA_PLATFORM=offscreen:configfile=smallest_screen.json"
        "HACKCAD_TEST_LETTERS=200")
    # Wider still, so that the workspace tabs shorten their names too.
    add_test(NAME shell.top_row_with_widest_letters COMMAND appearance_test theTopRowFits)
    hackcad_set_shell_environment(shell.top_row_with_widest_letters "QT_QPA_PLATFORM=offscreen:configfile=smallest_screen.json"
        "HACKCAD_TEST_LETTERS=300")

    # A window that nobody touches rests, on the same screens (#303).
    add_executable(idle_test shell/graphics.h shell/waiting.h shell/idle_test.cpp)
    target_link_libraries(idle_test PRIVATE hackcad_screens)
    hackcad_add_shell_test(idle_test)

    add_subdirectory(acceptance)
endif()

# --- build: the build description itself, checked on the desktop. The smoke builds for iPadOS and WebAssembly
# (R-APP-908) run the core tests alone.
if(CMAKE_CROSSCOMPILING)
    return()
endif()
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)

# Sources that must not compile, or must, with exactly what shell code gets to see.
foreach(probe IN ITEMS private_header kernel_header public_header)
    add_library(probe_${probe} OBJECT EXCLUDE_FROM_ALL buildsystem/probes/${probe}.cpp)
    target_link_libraries(probe_${probe} PRIVATE $<IF:$<BOOL:${HACKCAD_BUILD_SHELL}>,hackcad_shell,hackcad_core>)
endforeach()

# The same for code of the core itself: only the kernel adapter gets the kernel's headers.
add_library(probe_core_kernel_header OBJECT EXCLUDE_FROM_ALL buildsystem/probes/core_kernel_header.cpp)
target_include_directories(probe_core_kernel_header PRIVATE $<TARGET_PROPERTY:hackcad_core,INCLUDE_DIRECTORIES>)

# One warning in our own code, and one in a header that counts as a library's.
add_library(noisy_library INTERFACE IMPORTED)
set_target_properties(noisy_library PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/buildsystem/fixtures/noisy_library")
foreach(probe IN ITEMS own_warning library_warning
        designated_field system_name windows_name missing_include array_iterator # what Linux or Windows refused (#179)
        read_and_move unlisted_include) # what the test lint refuses; only in the compile database (#185)
    add_library(probe_${probe} OBJECT EXCLUDE_FROM_ALL buildsystem/probes/${probe}.cpp)
    target_link_libraries(probe_${probe} PRIVATE hackcad_warnings noisy_library)
endforeach()

# Every header of our own compiles alone; and one that does not, does not.
include(${PROJECT_SOURCE_DIR}/cmake/HackCADHeaders.cmake)
hackcad_add_header_checks()
hackcad_check_headers(probe_header_alone hackcad_report "${CMAKE_CURRENT_SOURCE_DIR}/buildsystem/fixtures/header_alone/needs_string.h")

set(tools "CMAKE=${CMAKE_COMMAND}" "CTEST=${CMAKE_CTEST_COMMAND}" "BUILD_DIR=${CMAKE_BINARY_DIR}" "CONFIG=$<CONFIG>")
set(shell_files "")
if(HACKCAD_BUILD_SHELL)
    set(shell_files "SHELL_LIBRARY=$<TARGET_FILE:hackcad_shell>" "SHELL_TESTS=$<TARGET_FILE:start_window_test>")
endif()

hackcad_add_build_test(build.manifest buildsystem/test_manifest.py ${tools})
hackcad_add_build_test(build.configure buildsystem/test_configure.py ${tools}
    "HOST_PRESET=${HACKCAD_HOST_PRESET}" "HOST_TRIPLET=${HACKCAD_HOST_TRIPLET}")
hackcad_add_build_test(build.no_qt_in_core buildsystem/test_no_qt.py "NM=${CMAKE_NM}"
    "CORE_LIBRARY=$<TARGET_FILE:hackcad_core>" "CORE_TESTS=$<TARGET_FILE:core_tests>" ${shell_files})
hackcad_add_build_test(build.shell_isolation buildsystem/test_shell_isolation.py ${tools})
set_tests_properties(build.shell_isolation PROPERTIES RUN_SERIAL ON) # it builds in this same folder
hackcad_add_build_test(build.kernel_boundary buildsystem/test_kernel_boundary.py ${tools}
    "CORE_TESTS=$<TARGET_FILE:core_tests>")
set_tests_properties(build.kernel_boundary PROPERTIES RUN_SERIAL ON) # it builds in this same folder
hackcad_add_build_test(build.labels buildsystem/test_labels.py ${tools})
set(fixture "GTEST_DIR=${GTest_DIR}" "CXX_COMPILER=${CMAKE_CXX_COMPILER}" "GENERATOR=${CMAKE_GENERATOR}"
    "MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}")
hackcad_add_build_test(build.failing_test_fails buildsystem/test_failing_test.py ${tools} ${fixture})
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND HACKCAD_WARNINGS_AS_ERRORS)
    hackcad_add_build_test(build.warnings buildsystem/test_warnings.py ${tools} "LIBCXX=${HACKCAD_HAS_LIBCXX}")
    set_tests_properties(build.warnings PROPERTIES RUN_SERIAL ON) # it builds in this same folder
endif()
hackcad_add_build_test(build.header_self_contained buildsystem/test_header_self_contained.py ${tools} "SHELL_BUILT=${HACKCAD_BUILD_SHELL}")
set_tests_properties(build.header_self_contained PROPERTIES RUN_SERIAL ON) # it builds in this same folder
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND NOT MSVC)
    hackcad_add_build_test(build.sanitizers buildsystem/test_sanitizers.py ${tools} ${fixture})
    hackcad_add_build_test(build.coverage_report buildsystem/test_coverage_report.py ${tools} ${fixture})
endif()
hackcad_add_build_test(build.comment_report buildsystem/test_comment_report.py)
set_tests_properties(build.comment_report PROPERTIES SKIP_RETURN_CODE 77) # without Doxygen
hackcad_add_build_test(build.screen_clauses buildsystem/test_screen_clauses.py)
hackcad_add_build_test(build.workflow buildsystem/test_workflow.py)
hackcad_add_build_test(build.smoke_summary buildsystem/test_smoke_summary.py)
hackcad_add_build_test(build.baselines buildsystem/test_baselines.py)
hackcad_add_build_test(build.acceptance_scripts buildsystem/test_acceptance_scripts.py)
hackcad_add_build_test(build.dependency_check buildsystem/test_dependency_check.py)
hackcad_add_build_test(build.benchmarks buildsystem/test_benchmarks.py)
hackcad_add_build_test(build.portable_names buildsystem/test_portable_names.py)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND NOT MSVC) # MSVC says it itself, as C4458 under /W4 (#308)
    hackcad_add_build_test(build.shadowed_members buildsystem/test_shadowed_members.py "BUILD_DIR=${CMAKE_BINARY_DIR}")
    set_tests_properties(build.shadowed_members PROPERTIES RUN_SERIAL ON) # it uses all processors
endif()
# clang-tidy on every file of src/ (#185); skipped where it is missing. It uses all processors, so it runs alone.
hackcad_add_build_test(lint buildsystem/test_lint.py "BUILD_DIR=${CMAKE_BINARY_DIR}" "CLANG_TIDY=${HACKCAD_CLANG_TIDY}")
set_tests_properties(lint PROPERTIES SKIP_RETURN_CODE 77 RUN_SERIAL ON)

# The record of libraries, with what this build really links.
set(built --built "opencascade=$<TARGET_PROPERTY:TKernel,TYPE>"
    --built "planegcs=$<TARGET_PROPERTY:unofficial::planegcs::planegcs,TYPE>")
if(HACKCAD_BUILD_SHELL)
    list(APPEND built --built "qtbase=$<TARGET_PROPERTY:Qt6::Core,TYPE>")
endif()
add_test(NAME dependency_record
    COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/check_dependencies.py" ${built})
set_tests_properties(dependency_record PROPERTIES LABELS build)

# The copy of the design that the mockup check reads, against the design where that is at hand.
add_test(NAME screen_clauses
    COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/screen_clauses.py" --check)
set_tests_properties(screen_clauses PROPERTIES LABELS build SKIP_RETURN_CODE 77)
