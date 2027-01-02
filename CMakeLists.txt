cmake_minimum_required(VERSION 3.21)

# Both before project(): they choose the toolchain, and with it where the libraries come from.
option(HACKCAD_BUILD_SHELL "Build the Qt desktop app; OFF builds the core and its tests without Qt" ON)
option(BUILD_TESTING "Build the tests" ON)
include(cmake/HackCADLibrarySource.cmake)

project(HackCAD VERSION 0.1.0 LANGUAGES C CXX) # C only for the contract test of the C interface
# The version the app shows (R-APP-910 C5): the release builds set it from the tag, every other build keeps the project's.
set(HACKCAD_VERSION "${PROJECT_VERSION}" CACHE STRING "The version the app shows, <major>.<minor>.<patch>")
if(NOT HACKCAD_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
    message(FATAL_ERROR "HACKCAD_VERSION must be <major>.<minor>.<patch>, not '${HACKCAD_VERSION}'")
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(WIN32) # windows.h without its min and max macros and without the rarely used parts: in one place for every file that includes it
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

include(cmake/HackCADLibraries.cmake)
include(cmake/HackCADWarnings.cmake)
include(cmake/HackCADChecks.cmake)
include(cmake/HackCADData.cmake)
include(cmake/HackCADSmoke.cmake)

# The core rebuilds the model on a thread of its own (R-HIST-002).
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

# The kernel adapter: the only code that gets Open CASCADE's headers (A-KERN-1). Its objects become part of the core.
add_library(hackcad_kernel OBJECT src/core/kernel/anatomy.cpp src/core/kernel/apart.cpp src/core/kernel/bores.cpp src/core/kernel/cut_face.cpp src/core/kernel/draft.cpp src/core/kernel/edge_profile.cpp src/core/kernel/edges.cpp src/core/kernel/extrude.cpp src/core/kernel/face.cpp src/core/kernel/follow.cpp src/core/kernel/grown.cpp src/core/kernel/hidden_lines.cpp src/core/kernel/loft.cpp src/core/kernel/measure.cpp src/core/kernel/motion.cpp src/core/kernel/openings.cpp src/core/kernel/outline.cpp src/core/kernel/path.cpp src/core/kernel/project.cpp src/core/kernel/push.cpp src/core/kernel/relief.cpp src/core/kernel/relief_direct.cpp src/core/kernel/revolve.cpp src/core/kernel/thread.cpp
    src/core/kernel/round.cpp src/core/kernel/shape_read.cpp src/core/kernel/shape_sound.cpp src/core/kernel/sharp.cpp src/core/kernel/shape_words.cpp src/core/kernel/shell.cpp src/core/kernel/solid.cpp src/core/kernel/split.cpp src/core/kernel/step_read.cpp src/core/kernel/step_write.cpp src/core/kernel/sweep.cpp src/core/kernel/tessellate.cpp src/core/kernel/accurate_mesh.cpp src/core/kernel/trace.cpp src/core/kernel/wrapped_round.cpp src/core/kernel/spline_grid.cpp src/core/kernel/carved.cpp)
target_include_directories(hackcad_kernel PRIVATE src)
target_link_libraries(hackcad_kernel PRIVATE hackcad_warnings TKBO TKBool TKFeat TKFillet TKHLR TKMesh TKOffset TKPrim TKTopAlgo
    TKDESTEP TKXCAF TKLCAF TKXSBase TKShHealing) # STEP; TKDESTEP loads the kernel's viewer modules, which HackCAD does not use
# Our copies of Open CASCADE's inline functions stay ours. On Linux an executable exports such a copy when a library
# also has one, and the library then calls ours: under the sanitizers, loft.cpp's NCollection_TListNode<int>::delNode
# (from BRepOffsetAPI_ThruSections' destructor) freed BRepMesh's list nodes, which its allocator places 4 bytes apart.
set_target_properties(hackcad_kernel PROPERTIES VISIBILITY_INLINES_HIDDEN ON)

# The core: no Qt. Shells see include/ only.
add_library(hackcad_core STATIC src/core/assembly/build_order.cpp src/core/assembly/fix_fit.cpp src/core/assembly/instance_commands.cpp src/core/assembly/instance_views.cpp src/core/assembly/instances.cpp src/core/assembly/interfaces.cpp src/core/assembly/interface_commands.cpp src/core/assembly/interface_views.cpp src/core/assembly/interference.cpp src/core/assembly/interference_json.cpp src/core/assembly/button_press.cpp src/core/assembly/study_collisions.cpp src/core/assembly/study_commands.cpp src/core/assembly/study_moving.cpp src/core/assembly/study_run.cpp src/core/assembly/study_stage.cpp src/core/assembly/study_views.cpp src/core/assembly/motion_study.cpp src/core/assembly/meetings.cpp src/core/assembly/lift_group.cpp src/core/assembly/lift_check.cpp src/core/assembly/lift_commands.cpp src/core/assembly/lift_views.cpp src/core/assembly/part_weight.cpp src/core/assembly/mate.cpp src/core/assembly/mate_commands.cpp src/core/assembly/mate_frames.cpp src/core/assembly/mate_picks.cpp src/core/assembly/gear_pairs.cpp src/core/assembly/gear_commands.cpp src/core/assembly/gear_motors.cpp src/core/assembly/gear_views.cpp src/core/assembly/belt_drive.cpp src/core/assembly/belt_commands.cpp src/core/assembly/belt_views.cpp src/core/assembly/rail_end.cpp src/core/assembly/shelf_parts.cpp src/core/assembly/mate_views.cpp src/core/assembly/mates.cpp src/core/assembly/meant.cpp src/core/assembly/offers.cpp src/core/assembly/placed_parts.cpp src/core/assembly/placing.cpp src/core/assembly/placing_commands.cpp src/core/assembly/placing_ends.cpp src/core/assembly/placing_rules.cpp src/core/assembly/placing_states.cpp src/core/assembly/placing_views.cpp src/core/assembly/placings.cpp src/core/assembly/scene.cpp src/core/assembly/solver.cpp src/core/assembly/motion_link.cpp src/core/assembly/motion_links.cpp src/core/assembly/link_commands.cpp src/core/assembly/link_views.cpp src/core/assembly/solver_free.cpp src/core/assembly/solver_ratios.cpp src/core/assembly/solver_rules.cpp src/core/assembly/solver_system.cpp src/core/assembly/test_fit.cpp src/core/assembly/touching.cpp src/core/assembly/views.cpp
    src/core/attach/attachment.cpp src/core/attach/body.cpp src/core/attach/offers.cpp
    src/core/attach/commands.cpp src/core/attach/copies.cpp src/core/attach/links.cpp src/core/attach/placed_copy.cpp src/core/attach/corner.cpp src/core/attach/named_features.cpp src/core/attach/follow.cpp src/core/attach/outline.cpp src/core/attach/overlays.cpp src/core/attach/overlay_commands.cpp src/core/attach/projection.cpp src/core/attach/projection_commands.cpp src/core/attach/sketch_faces.cpp src/core/attach/sources.cpp
    src/core/attach/views.cpp src/core/bodies.cpp src/core/csv.cpp src/core/commands.cpp src/core/disk.cpp
    src/core/cutting/contours.cpp src/core/cutting/dxf.cpp src/core/cutting/kerf.cpp src/core/cutting/layout.cpp
    src/core/cutting/pieces.cpp src/core/cutting/profile.cpp src/core/cutting/sources.cpp src/core/cutting/svg.cpp
    src/core/document.cpp src/core/cabinets/commands.cpp src/core/cabinets/views.cpp src/core/drawing/commands.cpp src/core/drawing/dimension.cpp src/core/drawing/dimension_commands.cpp src/core/drawing/dimension_layout.cpp
    src/core/drawing/dimension_room.cpp src/core/drawing/dimension_views.cpp src/core/drawing/dimensions.cpp src/core/drawing/face_lines.cpp src/core/drawing/face_symbols.cpp src/core/drawing/geometric_tolerance.cpp src/core/drawing/geometric_tolerance_commands.cpp src/core/drawing/geometric_tolerance_views.cpp src/core/drawing/hatching.cpp src/core/drawing/hidden_depth.cpp src/core/drawing/hole_table.cpp src/core/drawing/hole_table_commands.cpp src/core/drawing/hole_tables.cpp src/core/drawing/holes.cpp src/core/drawing/import.cpp src/core/drawing/layout.cpp src/core/drawing/lines.cpp src/core/drawing/page.cpp src/core/drawing/ring.cpp src/core/drawing/section_commands.cpp src/core/drawing/section_views.cpp src/core/drawing/sections.cpp src/core/drawing/sheet.cpp src/core/drawing/shown.cpp src/core/drawing/sizes.cpp src/core/drawing/threads.cpp
    src/core/drawing/title_block.cpp src/core/drawing/views.cpp src/core/electronics/battery_check.cpp src/core/electronics/board.cpp src/core/electronics/board_check.cpp src/core/electronics/make_room.cpp src/core/electronics/route_assist.cpp src/core/electronics/route_commands.cpp src/core/electronics/route_grid.cpp src/core/electronics/route_map.cpp src/core/electronics/board_commands.cpp src/core/electronics/board_form.cpp src/core/electronics/standoffs.cpp src/core/electronics/spoken.cpp src/core/electronics/stop_rule.cpp src/core/electronics/typed_board.cpp src/core/electronics/traced_board.cpp src/core/electronics/modules.cpp src/core/electronics/mounting_plate.cpp src/core/electronics/module_commands.cpp src/core/electronics/carrier.cpp src/core/electronics/enclosure.cpp src/core/electronics/port_opening.cpp src/core/electronics/cutouts.cpp src/core/electronics/case_commands.cpp src/core/electronics/case_links.cpp src/core/electronics/case_views.cpp src/core/electronics/cutout_commands.cpp src/core/electronics/enclosure_commands.cpp src/core/electronics/cable_check.cpp src/core/electronics/cable_curve.cpp src/core/electronics/cable_plan.cpp src/core/electronics/cables.cpp src/core/electronics/check_rows.cpp src/core/electronics/design_check.cpp src/core/electronics/board_shape.cpp src/core/electronics/board_views.cpp src/core/electronics/circuit_export.cpp src/core/electronics/copper.cpp src/core/electronics/flat.cpp src/core/electronics/placed.cpp src/core/electronics/rules.cpp src/core/electronics/commands.cpp
    src/core/electronics/board_json.cpp src/core/electronics/kicad_outline.cpp src/core/electronics/kicad_read.cpp src/core/electronics/linked.cpp src/core/electronics/linked_files.cpp src/core/electronics/linked_gone.cpp src/core/electronics/linked_models.cpp src/core/electronics/linked_paths.cpp
    src/core/electronics/linked_commands.cpp src/core/electronics/linked_copy.cpp src/core/electronics/linked_placed.cpp src/core/electronics/linked_reload.cpp src/core/electronics/linked_views.cpp src/core/electronics/linked_words.cpp src/core/electronics/loops.cpp src/core/electronics/sexpr.cpp src/core/electronics/step_board.cpp src/core/electronics/arrange.cpp src/core/electronics/board_template.cpp src/core/electronics/breadboard_commands.cpp src/core/electronics/breadboard_ground.cpp src/core/electronics/breadboard_maker.cpp src/core/electronics/breadboard_place.cpp src/core/electronics/breadboard_wires.cpp src/core/electronics/holes.cpp src/core/electronics/join_nets.cpp src/core/electronics/jumper.cpp src/core/electronics/jumper_body.cpp src/core/electronics/jumper_commands.cpp src/core/electronics/jumper_views.cpp src/core/electronics/links.cpp src/core/electronics/layout.cpp src/core/electronics/legs.cpp src/core/electronics/mechanism.cpp src/core/electronics/model_parts.cpp src/core/electronics/pins.cpp src/core/electronics/pin_list.cpp src/core/electronics/pin_names.cpp src/core/electronics/presets.cpp src/core/electronics/wiring_views.cpp src/core/electronics/pin_assign.cpp src/core/electronics/pin_commands.cpp src/core/electronics/promote.cpp src/core/electronics/promote_grid.cpp src/core/electronics/proto_commands.cpp src/core/electronics/rail_nets.cpp src/core/electronics/proto_views.cpp src/core/electronics/schematic.cpp src/core/electronics/schematic_box.cpp src/core/electronics/schematic_kept.cpp src/core/electronics/schematic_maker.cpp src/core/electronics/schematic_commands.cpp src/core/electronics/schematic_sides.cpp src/core/electronics/schematic_place.cpp src/core/electronics/schematic_route.cpp src/core/electronics/schematic_symbols.cpp src/core/electronics/schematic_views.cpp src/core/electronics/netlist.cpp src/core/electronics/views.cpp src/core/electronics/wire_commands.cpp src/core/electronics/wire_length.cpp src/core/electronics/wire_list.cpp src/core/electronics/wire_travel.cpp src/core/electronics/wiring.cpp src/core/electronics/wiring_commands.cpp src/core/eval/cache.cpp src/core/eval/model_board.cpp src/core/eval/model_enclosure.cpp src/core/eval/model_cutouts.cpp src/core/eval/evaluator.cpp src/core/eval/key.cpp
    src/core/eval/model_artwork.cpp src/core/eval/face_place.cpp src/core/eval/model_carving.cpp src/core/eval/model_cabinets.cpp src/core/eval/model_turning.cpp src/core/eval/model_edge_profiles.cpp src/core/eval/model_fits.cpp src/core/eval/model_holes.cpp src/core/eval/kept_mesh.cpp src/core/eval/model_imports.cpp src/core/eval/model_inlay.cpp src/core/eval/model_interfaces.cpp src/core/eval/model_joints.cpp src/core/eval/model_kept_parts.cpp src/core/eval/model_footprints.cpp src/core/eval/model_gears.cpp src/core/eval/model_gear_mounts.cpp src/core/eval/model_library.cpp src/core/eval/model_mirrors.cpp src/core/eval/model_openings.cpp src/core/eval/model_patterns.cpp src/core/eval/model_reads.cpp src/core/eval/model_rounds.cpp src/core/eval/model_stock.cpp src/core/eval/model_shape_reads.cpp src/core/eval/model_shapes.cpp src/core/eval/model_lips.cpp src/core/eval/model_snaps.cpp src/core/eval/model_flexures.cpp src/core/eval/model_flex.cpp src/core/eval/model_shells.cpp src/core/eval/model_splits.cpp src/core/eval/model_steps.cpp src/core/eval/split_layout.cpp src/core/eval/plan.cpp src/core/eval/preview.cpp src/core/eval/steps.cpp src/core/eval/views.cpp src/core/eval/worker.cpp src/core/features/cabinet.cpp src/core/features/edge_profile_commands.cpp src/core/features/extrude.cpp src/core/features/extrude_commands.cpp src/core/features/fit_commands.cpp src/core/features/fits.cpp src/core/features/flex_commands.cpp src/core/features/gear.cpp src/core/features/gear_mesh.cpp src/core/features/gear_teeth.cpp src/core/features/hole.cpp src/core/features/hole_commands.cpp src/core/features/hole_sizes.cpp src/core/features/joint.cpp src/core/features/pattern_commands.cpp src/core/features/round_commands.cpp src/core/features/shell_commands.cpp src/core/features/split_commands.cpp
    src/core/features/belt_loop.cpp src/core/features/extrude_views.cpp src/core/features/shape_commands.cpp src/core/files.cpp src/core/hc_api.cpp src/core/hc_circuit.cpp src/core/hc_cutting.cpp src/core/hc_depths.cpp src/core/hc_export.cpp src/core/hc_drawing.cpp src/core/hc_import.cpp src/core/hc_preview.cpp src/core/hc_library.cpp src/core/hc_printers.cpp src/core/hc_process_export.cpp src/core/hc_samples.cpp src/core/hc_saws.cpp src/core/saws/profile.cpp src/core/stock/cut.cpp src/core/stock/density.cpp src/core/stock/cut_list.cpp src/core/stock/glue_up.cpp src/core/hc_simulation.cpp src/core/hc_post.cpp src/core/hc_space.cpp src/core/hc_stock.cpp src/core/hc_support.cpp src/core/library/build.cpp src/core/library/insert_commands.cpp src/core/library/parts_list.cpp src/core/library/machines.cpp src/core/library/matches.cpp src/core/library/package.cpp src/core/library/electronic.cpp src/core/library/display.cpp src/core/library/spring.cpp src/core/library/part.cpp src/core/library/plate.cpp src/core/library/publish.cpp src/core/library/publish_view.cpp src/core/library/samples.cpp src/core/library/sketch_shapes.cpp src/core/library/search.cpp src/core/library/outline.cpp src/core/library/side_shape.cpp src/core/library/space.cpp src/core/library/space_layer.cpp src/core/library/space_requests.cpp src/core/library/space_suggestions.cpp src/core/library/view.cpp src/core/joints/commands.cpp src/core/joints/views.cpp src/core/history/face_steps.cpp src/core/history/replace_step.cpp src/core/history/chain.cpp src/core/history/history.cpp src/core/history/step_shapes.cpp src/core/history/coach.cpp src/core/history/views.cpp src/core/json.cpp src/core/model.cpp
    src/core/naming/names.cpp src/core/naming/reference.cpp
    src/core/cam/bit.cpp src/core/cam/bit_library.cpp src/core/cam/blank_left.cpp src/core/cam/choice.cpp src/core/cam/choice_view.cpp src/core/cam/commands.cpp src/core/cam/copper.cpp src/core/cam/crossings.cpp src/core/cam/isolate.cpp src/core/cam/milled_board.cpp src/core/cam/project_board.cpp src/core/cam/project_board_view.cpp src/core/cam/board_update.cpp src/core/cam/copper_check.cpp src/core/cam/board_layers.cpp src/core/cam/board_lines.cpp src/core/cam/board_commands.cpp src/core/cam/board_job.cpp src/core/cam/job_fields.cpp src/core/cam/board_views.cpp src/core/cam/depth.cpp src/core/cam/feeds.cpp src/core/cam/job.cpp src/core/cam/surface_map.cpp src/core/cam/height_map.cpp src/core/cam/height_commands.cpp src/core/cam/height_views.cpp src/core/cam/height_doubt.cpp src/core/cam/cut_before.cpp src/core/cam/height_spot.cpp src/core/cam/probe_file.cpp src/core/cam/material.cpp src/core/cam/gcode_course.cpp src/core/cam/gcode_header.cpp src/core/cam/gcode_reader.cpp src/core/cam/gcode_template.cpp src/core/cam/gcode_writer.cpp src/core/cam/air_cut.cpp src/core/cam/held_back.cpp src/core/cam/machine_setup.cpp src/core/cam/machine_store.cpp src/core/cam/machine.cpp src/core/cam/placement.cpp src/core/cam/post.cpp src/core/cam/post_files.cpp src/core/cam/post_rules.cpp src/core/cam/touch_off.cpp src/core/cam/clear.cpp src/core/cam/face_work.cpp src/core/cam/hole_path.cpp src/core/cam/hole_place.cpp src/core/cam/hole_work.cpp src/core/cam/line_work.cpp src/core/cam/made.cpp src/core/cam/v_cut.cpp src/core/cam/work_parts.cpp src/core/cam/follow.cpp src/core/cam/order.cpp src/core/cam/proposals.cpp src/core/cam/remaining.cpp src/core/cam/workholding.cpp src/core/cam/grip.cpp src/core/cam/stock_field.cpp src/core/cam/part_heights.cpp src/core/cam/run_time.cpp src/core/cam/program.cpp src/core/cam/simulation.cpp src/core/cam/uncut.cpp src/core/cam/playback.cpp src/core/cam/stock_picture.cpp src/core/cam/job_key.cpp src/core/cam/simulation_report.cpp src/core/cam/space.cpp src/core/cam/tabs.cpp src/core/cam/pin_work.cpp src/core/cam/side_export.cpp src/core/cam/turn.cpp src/core/cam/turn_view.cpp src/core/cam/toolpath.cpp src/core/cam/unreached.cpp src/core/cam/workpiece.cpp src/core/cam/toolpaths_view.cpp src/core/cam/views.cpp src/core/hc_bits.cpp src/core/hc_machines.cpp
    src/core/plans/choice.cpp src/core/plans/exploded.cpp src/core/plans/joinery.cpp src/core/plans/page.cpp src/core/plans/parts.cpp src/core/plans/templates.cpp src/core/plans/three_views.cpp src/core/plans/views.cpp
    src/core/naming/scheme.cpp src/core/naming/stored.cpp src/core/naming/words.cpp src/core/attach/repair.cpp
    src/core/marks/commands.cpp src/core/marks/face_marks.cpp src/core/measure_views.cpp src/core/messages.cpp src/core/modules.cpp src/core/printers.cpp src/core/exchange/by_process.cpp src/core/exchange/facets.cpp src/core/exchange/files.cpp src/core/exchange/import_commands.cpp src/core/exchange/import_file.cpp src/core/exchange/mesh_file.cpp src/core/exchange/references.cpp src/core/exchange/names.cpp src/core/exchange/shapes.cpp src/core/exchange/step_export.cpp src/core/exchange/stl.cpp src/core/exchange/three_mf.cpp src/core/exchange/three_mf_plan.cpp src/core/exchange/three_mf_write.cpp src/core/exchange/views.cpp src/core/print/bed_check.cpp src/core/print/hull.cpp src/core/print/lying.cpp src/core/print/orient.cpp src/core/print/orient_views.cpp src/core/print/pack.cpp src/core/print/plates.cpp src/core/print/process.cpp src/core/print/slot_commands.cpp src/core/print/slot_store.cpp src/core/print/slots.cpp src/core/profiles.cpp src/core/project_commands.cpp src/core/queries.cpp src/core/recovery.cpp src/core/schema.cpp src/core/session.cpp src/core/starters.cpp src/core/tutorials.cpp src/core/tolerance/commands.cpp src/core/tolerance/iso286.cpp src/core/tolerance/tolerance.cpp src/core/tolerance/views.cpp src/core/stock/library.cpp src/core/stock/lumber_order.cpp src/core/stock/project.cpp src/core/stock/sheet_layout.cpp src/core/sketch/commands.cpp src/core/sketch/curves.cpp
    src/core/sketch/dimension_commands.cpp src/core/sketch/dimensions.cpp
    src/core/sketch/corners.cpp src/core/sketch/corner_build.cpp src/core/sketch/corner_commands.cpp src/core/sketch/polygons.cpp src/core/sketch/polygon_turn.cpp src/core/sketch/edit.cpp src/core/sketch/fillet.cpp src/core/sketch/mirror.cpp src/core/sketch/offset.cpp src/core/sketch/overlay.cpp src/core/sketch/pattern.cpp src/core/sketch/pattern_commands.cpp src/core/sketch/placed.cpp src/core/sketch/spline_points.cpp src/core/sketch/trim.cpp
    src/core/sketch/clash.cpp src/core/sketch/fits.cpp src/core/sketch/measure.cpp src/core/sketch/freedom.cpp src/core/sketch/gcs_model.cpp src/core/sketch/gcs_rules.cpp src/core/sketch/part.cpp src/core/sketch/regions.cpp src/core/sketch/matching.cpp
    src/core/sketch/shapes.cpp src/core/sketch/sizes.cpp src/core/sketch/shape_rules.cpp src/core/sketch/sketch.cpp
    src/core/sketch/sketch_json.cpp src/core/sketch/solver.cpp src/core/sketch/spline.cpp src/core/sketch/text_commands.cpp src/core/sketch/text_commands.h src/core/sketch/steps.cpp src/core/sketch/suggest.cpp src/core/sketch/views.cpp src/core/sketch/words.cpp
    src/core/sketch/figures.cpp src/core/sketch/lock_position.cpp src/core/sketch/missing.cpp src/core/sketch/outlines.cpp src/core/sketch/standing.cpp
    src/core/artwork/colour.cpp src/core/artwork/commands.cpp src/core/artwork/drawing.cpp src/core/artwork/dxf.cpp src/core/artwork/font.cpp src/core/artwork/outlines.cpp src/core/artwork/scale.cpp src/core/artwork/stroke.cpp src/core/artwork/svg.cpp src/core/artwork/text.cpp src/core/artwork/views.cpp src/core/artwork/words.cpp src/core/carving/base64.cpp src/core/carving/commands.cpp src/core/carving/depths.cpp src/core/carving/from_model.cpp src/core/carving/picture.cpp src/core/carving/png_read.cpp src/core/carving/png_write.cpp src/core/carving/poles.cpp src/core/carving/tiff_read.cpp src/core/carving/views.cpp src/core/inlay/commands.cpp src/core/inlay/rings.cpp src/core/inlay/shape.cpp
    src/core/turning/commands.cpp src/core/turning/profile.cpp src/core/turning/template.cpp src/core/turning/views.cpp
    src/core/title.cpp src/core/units.cpp src/core/zip.cpp
    src/core/params/commands.cpp src/core/params/conditions.cpp src/core/params/edits.cpp src/core/params/expression.cpp src/core/params/joint_limits.cpp
    src/core/params/names.cpp src/core/params/parameters.cpp src/core/params/reuse.cpp src/core/params/sets.cpp src/core/params/stock_sizes.cpp src/core/params/sizes.cpp src/core/params/variant_commands.cpp
    src/core/params/variant_views.cpp src/core/params/variants.cpp src/core/params/views.cpp)
set_source_files_properties(src/core/title.cpp PROPERTIES COMPILE_DEFINITIONS "HACKCAD_VERSION=\"${HACKCAD_VERSION}\"")
target_include_directories(hackcad_core PUBLIC include PRIVATE src "${HACKCAD_GENERATED}")
target_link_libraries(hackcad_core PRIVATE hackcad_kernel hackcad_warnings Eigen3::Eigen unofficial::planegcs::planegcs Threads::Threads)
include(cmake/HackCADLibraryList.cmake)
hackcad_write_library_list(hackcad_core hackcad_kernel)

# The check of a package's signature with the system's own cryptography (R-APP-019): no Qt, so that the tests of the core
# use it as the app does. The core itself checks no signature; the app hands it this check.
add_library(hackcad_signature STATIC src/shell/package_signature.cpp src/shell/package_signature.h)
target_link_libraries(hackcad_signature PRIVATE hackcad_warnings)
if(APPLE)
    target_sources(hackcad_signature PRIVATE src/shell/cf_owned.h src/shell/package_signature_mac.cpp)
    target_link_libraries(hackcad_signature PRIVATE "-framework Security" "-framework CoreFoundation")
elseif(WIN32)
    target_sources(hackcad_signature PRIVATE src/shell/package_signature_windows.cpp)
    target_link_libraries(hackcad_signature PRIVATE bcrypt)
else()
    target_sources(hackcad_signature PRIVATE src/shell/package_signature_linux.cpp) # libcrypto through dlopen
    target_link_libraries(hackcad_signature PRIVATE ${CMAKE_DL_LIBS})
endif()

# The part of the 3D view that needs no graphics device: the camera, and what is under the pointer. No Qt either.
add_library(hackcad_scene STATIC src/render/camera.cpp src/render/cut.cpp src/render/detail.cpp src/render/drawing.cpp src/render/ghosts.cpp src/render/in_front.cpp src/render/scene.cpp src/render/scene_body.cpp src/render/scene_pick.cpp src/render/section.cpp)
target_include_directories(hackcad_scene PUBLIC include src/render) # of the core, only the C interface
target_link_libraries(hackcad_scene PRIVATE hackcad_warnings)

# The text of a tester's problem report (A-RPT-1 P1): a pure function, no Qt.
add_library(hackcad_report STATIC src/report/report.cpp src/report/report.h)
target_include_directories(hackcad_report PUBLIC src/report)
target_link_libraries(hackcad_report PRIVATE hackcad_warnings)

if(HACKCAD_BUILD_SHELL)
    # The renderer (A-REND-1), the only code that gets Dawn's headers.
    add_library(hackcad_renderer STATIC src/render/renderer.cpp src/render/renderer_pen.cpp src/render/render_support.cpp)
    target_link_libraries(hackcad_renderer PUBLIC hackcad_scene PRIVATE hackcad_warnings dawn::webgpu_dawn)

    # The app without its main(), so that tests can open the same windows.
    add_library(hackcad_shell STATIC src/shell/bottom_view.cpp src/shell/bottom_view.h src/shell/self_measure.cpp src/shell/self_measure.h src/shell/ground_grid.cpp src/shell/ground_grid.h src/shell/cards.cpp src/shell/cards.h src/shell/length_field.cpp src/shell/length_field.h
        src/shell/interface_scale.cpp src/shell/interface_scale.h src/shell/scroll_dialog.cpp src/shell/scroll_dialog.h src/shell/interface_style.cpp src/shell/interface_style.h
        src/shell/value_field.cpp src/shell/value_field.h src/shell/value_in_place.cpp src/shell/value_in_place.h
        src/shell/sketch_dimension.cpp src/shell/sketch_dimension.h src/shell/parameters.cpp src/shell/parameters.h
        src/shell/name_list.cpp src/shell/name_list.h src/shell/popups.cpp src/shell/popups.h src/shell/uses_popup.cpp src/shell/uses_popup.h
        src/shell/new_parameter_dialog.cpp src/shell/new_parameter_dialog.h src/shell/value_dialog.cpp src/shell/value_dialog.h
        src/shell/delete_parameter_dialog.cpp src/shell/delete_parameter_dialog.h src/shell/dimension_lines.cpp src/shell/dimension_lines.h
        src/shell/latest_job.h src/shell/give_back_view.h src/shell/lock.cpp src/shell/lock.h src/shell/parameters_panel.cpp src/shell/parameters_panel.h
        src/shell/parameters_tree.cpp src/shell/parameters_tree.h src/shell/parameters_editor.cpp src/shell/parameters_editor.h
        src/shell/choice_button.cpp src/shell/choice_button.h src/shell/compact_button.cpp src/shell/compact_button.h src/shell/extrude_arrow.cpp src/shell/extrude_arrow.h src/shell/extrude_mode.cpp src/shell/extrude_mode.h
        src/shell/extrude_panel.cpp src/shell/extrude_panel.h src/shell/operation_panel_parts.cpp src/shell/operation_panel_parts.h src/shell/condition_row.cpp src/shell/condition_row.h src/shell/tool_panel.h src/shell/mate_keeping.cpp src/shell/mate_keeping.h src/shell/mate_mode.cpp src/shell/mate_mode.h src/shell/mate_notice.cpp
    src/shell/mate_notice.h
    src/shell/mate_offers.cpp src/shell/mate_offers.h src/shell/mate_panel.cpp src/shell/mate_panel.h src/shell/mate_rows.cpp src/shell/mate_rows.h src/shell/make_it_move.cpp src/shell/make_it_move.h src/shell/matching_card.cpp src/shell/matching_card.h src/shell/named_features_card.cpp src/shell/named_features_card.h
        src/shell/paste_parameters_dialog.cpp src/shell/paste_parameters_dialog.h
        src/shell/model_tree.cpp src/shell/model_tree.h src/shell/model_tree_modes.cpp src/shell/model_tree_rows.h src/shell/name_field.cpp src/shell/name_field.h src/shell/properties_name.cpp src/shell/properties_name.h src/shell/body_processes.cpp src/shell/body_processes.h src/shell/process_chips.cpp src/shell/process_chips.h src/shell/process_picks.cpp src/shell/process_picks.h src/shell/timeline.cpp src/shell/timeline_history.cpp src/shell/timeline_input.cpp src/shell/timeline.h src/shell/history_mode.cpp src/shell/history_mode.h src/shell/step_pictures.cpp src/shell/step_pictures.h src/shell/timeline_step.cpp src/shell/timeline_step.h src/shell/step_views.cpp src/shell/step_views.h src/shell/status_block.cpp src/shell/status_block.h src/shell/display_mode.cpp src/shell/display_mode.h src/shell/see_through.cpp src/shell/see_through.h src/shell/reference_status.cpp src/shell/reference_status.h src/shell/step_framing.cpp src/shell/step_framing.h src/shell/face_menu.cpp src/shell/face_menu.h src/shell/step_edit.cpp src/shell/step_edit.h src/shell/used_by.cpp src/shell/used_by.h src/shell/final_result.cpp src/shell/final_result.h src/shell/split_view.cpp src/shell/split_view.h src/shell/native_window.h src/shell/pictures.cpp src/shell/pictures.h src/shell/pictures_kinds.cpp src/shell/pictures_shapes.h src/shell/pictures_stock.cpp src/shell/pictures_tools.cpp
        src/shell/profile_store.cpp src/shell/profile_store.h src/shell/tool_words.cpp src/shell/tool_words.h
        src/shell/guided_help.cpp src/shell/guided_help.h src/shell/help_topic.cpp src/shell/help_topic.h src/shell/motion_hints.cpp src/shell/motion_hints.h src/shell/motion_picture.cpp
        src/shell/motion_picture.h src/shell/step_card.cpp src/shell/step_card.h src/shell/tool_guide.cpp src/shell/tool_guide.h src/shell/tool_steps.cpp src/shell/tool_steps.h
        src/shell/tool_use_count.cpp src/shell/tool_use_count.h
        src/shell/type_dialog.cpp src/shell/type_dialog.h src/shell/search_index.cpp src/shell/search_index.h
        src/shell/camera_keys.h src/shell/command_search.cpp src/shell/command_search.h src/shell/credential_store.h src/shell/feedback_sink.h
        src/shell/github_sink.cpp src/shell/github_sink.h src/shell/update_check.cpp src/shell/update_check.h src/shell/file_open.cpp src/shell/file_open.h
        src/shell/report_details.cpp src/shell/report_details.h
        src/shell/report_dialog.cpp src/shell/report_dialog.h src/shell/tester_reports.cpp src/shell/tester_reports.h
        src/shell/tester_reports_page.cpp src/shell/tester_reports_page.h
        src/shell/measure_mode.cpp src/shell/measure_mode.h src/shell/measure_panel.cpp src/shell/measure_panel.h
        src/shell/section_mode.cpp src/shell/section_mode.h src/shell/section_panel.cpp src/shell/section_panel.h src/shell/view_pill.cpp src/shell/view_pill.h
        src/shell/project.cpp src/shell/project.h src/shell/project_files.cpp src/shell/project_files.h src/shell/project_name.cpp
        src/shell/project_name.h src/shell/project_types.cpp src/shell/project_types.h src/shell/rebuild_mode.cpp src/shell/rebuild_mode.h
        src/shell/rebuild_state.cpp src/shell/rebuild_state.h src/shell/render_image.cpp src/shell/render_image.h src/shell/repair_card.cpp src/shell/repair_card.h
        src/shell/repair_mode.cpp src/shell/repair_mode.h src/shell/repair_state.cpp src/shell/repair_state.h src/shell/restore_dialog.cpp
        src/shell/restore_dialog.h src/shell/screen_part.h src/shell/empty_menu.h src/shell/selection.cpp src/shell/selection.h src/shell/settings.cpp src/shell/slicers.cpp src/shell/slicers.h
        src/shell/settings.h src/shell/settings_dialog.cpp src/shell/settings_dialog.h src/shell/side_panel.cpp
        src/shell/side_panel.h src/shell/sample_gallery.cpp src/shell/sample_gallery.h src/shell/sample_publish_dialog.cpp src/shell/sample_publish_dialog.h src/shell/start_recent.cpp src/shell/start_recent.h src/shell/start_screen.cpp src/shell/start_screen.h src/shell/start_window.cpp
        src/shell/start_window.h src/shell/short_label.cpp src/shell/short_label.h src/shell/steady_scroll_area.cpp src/shell/steady_scroll_area.h
        src/shell/status_bar.cpp src/shell/status_bar.h src/shell/theme.cpp src/shell/theme.h
        src/shell/tool_bar.cpp src/shell/tool_bar.h src/shell/tool_button.cpp src/shell/tool_button.h
        src/shell/tool_card.cpp src/shell/tool_card.h src/shell/picture_offer.cpp src/shell/picture_offer.h
        src/shell/picture_toggle.cpp src/shell/picture_toggle.h
        src/shell/tool_register.cpp src/shell/tool_register.h src/shell/sketch_bar.cpp src/shell/sketch_bar.h
        src/shell/sketch_arrows.cpp src/shell/sketch_arrows.h src/shell/sketch_axes.cpp src/shell/sketch_axes.h src/shell/sketch_rulers.cpp src/shell/sketch_rulers.h src/shell/sketch_origin.cpp src/shell/sketch_origin.h src/shell/sketch_pattern.cpp src/shell/sketch_pattern.h src/shell/sketch_pattern_panel.cpp src/shell/sketch_pattern_panel.h src/shell/sketch_origin_mark.cpp src/shell/sketch_origin_mark.h src/shell/sketch_canvas.cpp src/shell/sketch_canvas.h src/shell/sketch_mode.cpp src/shell/sketch_mode.h
        src/shell/sketch_placement.cpp src/shell/sketch_placement.h src/shell/sketch_shelf.cpp src/shell/sketch_shelf.h src/shell/sketch_copy_mode.cpp src/shell/sketch_copy_mode.h
        src/shell/sketch_links.cpp src/shell/sketch_links.h
        src/shell/sketch_offer.cpp src/shell/sketch_offer.h src/shell/sketch_clash.cpp src/shell/sketch_clash.h src/shell/clash_card.cpp src/shell/clash_card.h src/shell/clash_question.h src/shell/sketch_clash_card.h src/shell/sentence_button.cpp src/shell/sentence_button.h src/shell/place_beside.cpp src/shell/place_beside.h
        src/shell/sketch_command.cpp src/shell/sketch_command.h
        src/shell/sketch_edits.cpp src/shell/sketch_edits.h src/shell/sketch_geometry.cpp src/shell/sketch_geometry.h src/shell/sketch_glyphs.cpp src/shell/sketch_glyphs.h src/shell/sketch_helpers.cpp src/shell/sketch_helpers.h
        src/shell/sketch_note.h src/shell/sketch_picks.cpp src/shell/sketch_picks.h src/shell/sketch_pace.cpp src/shell/sketch_pace.h src/shell/sketch_face_tint.cpp src/shell/sketch_face_tint.h src/shell/sketch_from_part.cpp src/shell/sketch_from_part.h src/shell/sketch_project.cpp src/shell/sketch_project.h src/shell/sketch_shape.cpp src/shell/sketch_shape.h
        src/shell/bodies_button.cpp src/shell/bodies_button.h src/shell/mark_toggle.cpp src/shell/mark_toggle.h src/shell/plane_buttons.cpp src/shell/plane_buttons.h src/shell/mark_room.cpp src/shell/mark_room.h src/shell/rule_list.cpp src/shell/rule_list.h
        src/shell/rule_picker.cpp src/shell/rule_picker.h src/shell/sketch_constrain.cpp src/shell/sketch_constrain.h
        src/shell/sketch_marks.cpp src/shell/sketch_marks.h src/shell/sketch_corners.cpp src/shell/sketch_corners.h src/shell/corners_panel.cpp src/shell/corners_panel.h src/shell/titled_column.h src/shell/polygon_panel.cpp src/shell/polygon_panel.h src/shell/turning_picture.cpp src/shell/turning_picture.h src/shell/sketch_turning.cpp src/shell/sketch_turning.h
        src/shell/artwork_mode.cpp src/shell/artwork_mode.h src/shell/artwork_panel.cpp src/shell/artwork_panel.h src/shell/bit_picture.cpp src/shell/bit_picture.h src/shell/drawing_drop.cpp src/shell/drawing_drop.h src/shell/drawing_fields.cpp src/shell/drawing_fields.h src/shell/drawing_file.cpp src/shell/drawing_file.h src/shell/drawing_picture.cpp src/shell/drawing_picture.h src/shell/font_letters.cpp src/shell/font_letters.h src/shell/place_fields.cpp src/shell/place_fields.h src/shell/sketch_text.cpp src/shell/sketch_text.h src/shell/sketch_text_panel.cpp src/shell/sketch_text_panel.h src/shell/text_fields.cpp src/shell/text_fields.h src/shell/view_rings.cpp src/shell/view_rings.h
        src/shell/inlay_mode.cpp src/shell/inlay_mode.h src/shell/inlay_panel.cpp src/shell/inlay_panel.h
        src/shell/depth_picture_file.cpp src/shell/depth_picture_file.h src/shell/relief_mode.cpp src/shell/relief_mode.h src/shell/relief_panel.cpp src/shell/relief_panel.h src/shell/relief_source.cpp src/shell/relief_source.h
        src/shell/turning_panel.cpp src/shell/turning_panel.h src/shell/overlay_panel.cpp src/shell/overlay_panel.h src/shell/overlay_card.cpp src/shell/overlay_card.h src/shell/overlay_ghost.cpp src/shell/overlay_ghost.h src/shell/overlay_use.h
    src/shell/seen_from.cpp src/shell/seen_from.h src/shell/shape_picture.cpp src/shell/shape_picture.h src/shell/shape_placing.cpp src/shell/shape_placing.h src/shell/sketch_overlays.cpp src/shell/sketch_overlays.h src/shell/sketch_rule_kinds.cpp src/shell/sketch_rule_kinds.h
        src/shell/sketch_rules.cpp src/shell/sketch_rules.h src/shell/sketch_sizes.cpp src/shell/sketch_sizes.h
        src/shell/sketch_targets.cpp src/shell/sketch_targets.h src/shell/click_label.cpp src/shell/click_label.h
        src/shell/sketch_tool.h src/shell/sketch_tools.cpp src/shell/sketch_tools.h src/shell/sketch_values.cpp src/shell/sketch_values.h src/shell/axis_widget.cpp
        src/shell/axis_widget.h src/shell/camera_turn.cpp src/shell/camera_turn.h src/shell/picture_button.cpp src/shell/picture_button.h
        src/shell/view_corner.cpp src/shell/view_corner.h src/shell/view_layer.cpp src/shell/view_layer.h src/shell/window_thread.h src/shell/view_cube.cpp src/shell/view_cube.h src/shell/view_modes.cpp src/shell/view_modes.h
        src/shell/view_pictures.cpp src/shell/view_pictures.h src/shell/view_row.cpp src/shell/view_row.h src/shell/viewport.cpp src/shell/viewport_input.cpp src/shell/viewport.h src/shell/workspace_frame.cpp src/shell/workspace_frame.h
        src/shell/window_watch.cpp src/shell/window_watch.h src/shell/wrapped_label.cpp src/shell/wrapped_label.h
        src/shell/workspace_mode.cpp src/shell/workspace_mode.h src/shell/workspace_modes.cpp src/shell/sketch_part.cpp src/shell/sketch_part.h src/shell/sketch_in_place.cpp src/shell/sketch_in_place.h
        src/shell/tutorial_controls.cpp src/shell/tutorial_controls.h src/shell/tutorial_mode.cpp src/shell/tutorial_mode.h src/shell/tutorial_offer.cpp src/shell/tutorial_offer.h
        src/shell/tutorial_panel.cpp src/shell/tutorial_panel.h src/shell/tutorial_pointer.cpp src/shell/tutorial_pointer.h src/shell/tutorial_start.cpp src/shell/tutorial_start.h "${HACKCAD_GENERATED}/tutorial_texts.h"
        src/shell/workspace_tabs.cpp src/shell/workspace_tabs.h src/shell/top_row.cpp src/shell/top_row.h src/shell/type_chip.cpp src/shell/type_chip.h src/shell/library_rail.cpp src/shell/library_rail.h src/shell/library_insert.cpp src/shell/library_insert.h
        src/shell/library_drag.cpp src/shell/library_drag.h src/shell/library_placing.cpp src/shell/library_placing.h src/shell/travel_envelope.cpp src/shell/travel_envelope.h
        src/shell/assembly_bar.cpp src/shell/assembly_bar.h src/shell/assembly_links.cpp src/shell/assembly_links.h src/shell/drive_box.cpp src/shell/drive_box.h src/shell/joint_drive.cpp src/shell/joint_drive.h
        src/shell/assembly_tool.cpp src/shell/assembly_tool.h src/shell/way_arrows.cpp src/shell/way_arrows.h
        src/shell/placement_list.cpp src/shell/placement_list.h src/shell/placement_marks.cpp src/shell/placement_marks.h
        src/shell/position_mode.cpp src/shell/position_mode.h src/shell/position_panel.cpp src/shell/position_panel.h src/shell/position_clash.cpp src/shell/position_clash.h src/shell/position_rows.cpp src/shell/position_rows.h src/shell/lift_checks.cpp src/shell/lift_checks.h src/shell/lift_mode.cpp src/shell/lift_mode.h src/shell/lift_panel.cpp src/shell/lift_panel.h src/shell/belt_mode.cpp src/shell/belt_mode.h src/shell/belt_panel.cpp src/shell/belt_panel.h src/shell/snap_mode.cpp src/shell/snap_mode.h src/shell/snap_panel.cpp src/shell/snap_panel.h
        src/shell/gear_drive.cpp src/shell/gear_drive.h src/shell/gear_link_box.cpp src/shell/gear_link_box.h src/shell/gear_mode.cpp src/shell/gear_mode.h
        src/shell/gear_panel.cpp src/shell/gear_panel.h src/shell/gear_preview.cpp src/shell/gear_preview.h src/shell/picked_place.cpp src/shell/picked_place.h
        src/shell/link_mode.cpp src/shell/link_mode.h src/shell/link_panel.cpp src/shell/link_panel.h src/shell/assembly_list.cpp src/shell/assembly_list.h src/shell/assembly_mates.cpp src/shell/assembly_mates.h src/shell/assembly_mode.cpp src/shell/assembly_mode.h src/shell/assembly_picks.cpp src/shell/assembly_picks.h
        src/shell/assembly_properties.cpp src/shell/assembly_properties.h src/shell/assembly_scene.cpp src/shell/assembly_scene.h src/shell/assembly_tree.cpp src/shell/assembly_tree.h src/shell/assembly_work.cpp src/shell/assembly_work.h
        src/shell/stock_cards.cpp src/shell/stock_cards.h src/shell/stock_facts.cpp src/shell/stock_facts.h src/shell/stock_library.cpp src/shell/stock_library.h
        src/shell/finish_choice.cpp src/shell/finish_choice.h src/shell/machined_mode.cpp src/shell/machined_mode.h src/shell/machined_panel.cpp src/shell/machined_panel.h
        src/shell/fit_list.cpp src/shell/fit_list.h src/shell/fit_picture.cpp src/shell/fit_picture.h src/shell/tolerance_panel.cpp
        src/shell/tolerance_panel.h src/shell/tolerance_mode.cpp src/shell/tolerance_mode.h src/shell/sheet_tolerance.cpp src/shell/sheet_tolerance.h
        src/shell/saw_library.cpp src/shell/saw_library.h src/shell/metal_bar_mode.cpp src/shell/metal_bar_mode.h src/shell/metal_bar_panel.cpp
        src/shell/metal_bar_panel.h src/shell/metal_shelf.cpp src/shell/metal_shelf.h src/shell/stock_cut_mode.cpp src/shell/stock_cut_mode.h src/shell/stock_cut_panel.cpp
        src/shell/stock_cut_panel.h src/shell/stock_cuts.cpp src/shell/stock_cuts.h
        src/shell/joint_ghost.cpp src/shell/joint_ghost.h src/shell/joint_mode.cpp src/shell/joint_mode.h src/shell/joint_panel.cpp src/shell/joint_panel.h src/shell/longer_parts.cpp src/shell/longer_parts.h src/shell/previewed_mode.cpp src/shell/previewed_mode.h
        src/shell/length_fields.cpp src/shell/length_fields.h src/shell/cabinets.cpp src/shell/cabinets.h src/shell/stocked_panel.cpp src/shell/stocked_panel.h
        src/shell/fit_places.cpp src/shell/fit_places.h src/shell/fit_test.cpp src/shell/fit_test.h src/shell/fit_notice.cpp src/shell/fit_notice.h
        src/shell/motion_run.cpp src/shell/motion_run.h src/shell/motion_player.cpp src/shell/motion_player.h src/shell/motion_studies.cpp src/shell/motion_studies.h src/shell/motion_graph.cpp src/shell/motion_graph.h src/shell/motion_card.cpp src/shell/motion_card.h src/shell/motion_table.cpp src/shell/motion_table.h src/shell/motion_panel.cpp src/shell/motion_panel.h src/shell/motion_mode.cpp src/shell/motion_mode.h
        src/shell/exploded_view.cpp src/shell/exploded_view.h src/shell/explode_controls.cpp src/shell/explode_controls.h src/shell/interference_check.cpp src/shell/interference_check.h src/shell/bill_dialog.cpp src/shell/bill_dialog.h src/shell/bill_pages.cpp src/shell/bill_pages.h src/shell/explode_panel.cpp src/shell/explode_panel.h src/shell/explode_mode.cpp src/shell/explode_mode.h src/shell/test_fit_panel.cpp src/shell/test_fit_panel.h src/shell/test_fit_mode.cpp src/shell/test_fit_mode.h
        src/shell/cabinet_panel.cpp src/shell/cabinet_panel.h src/shell/cabinet_mode.cpp src/shell/cabinet_mode.h src/shell/cabinet_facts.cpp src/shell/cabinet_facts.h
        src/shell/drawer_section.cpp src/shell/drawer_section.h src/shell/drawers_panel.cpp src/shell/drawers_panel.h src/shell/drawers_mode.cpp src/shell/drawers_mode.h
        src/shell/board_ends.cpp src/shell/board_ends.h src/shell/glue_up_panel.cpp src/shell/glue_up_panel.h src/shell/glue_up_mode.cpp src/shell/glue_up_mode.h src/shell/turning_mode.cpp src/shell/turning_mode.h
        src/shell/bit_editor.cpp src/shell/bit_editor.h src/shell/bit_icon.cpp src/shell/bit_icon.h src/shell/bit_library.cpp src/shell/bit_library.h src/shell/library_shelf.cpp src/shell/library_shelf.h src/shell/bit_words.cpp src/shell/bit_words.h
        src/shell/cut_depth.cpp src/shell/cut_depth.h src/shell/cut_panel.cpp src/shell/cut_panel.h src/shell/cut_shape.cpp src/shell/cut_shape.h src/shell/cam_paths.cpp src/shell/cam_paths.h src/shell/toolpath_layer.cpp src/shell/toolpath_layer.h
        src/shell/rate_field.cpp src/shell/rate_field.h src/shell/tool_library_dialog.cpp src/shell/tool_library_dialog.h
        src/shell/blank_layer.cpp src/shell/blank_layer.h src/shell/box_shape.cpp src/shell/box_shape.h src/shell/hold_shapes.cpp src/shell/hold_shapes.h src/shell/workholding_field.cpp src/shell/workholding_field.h src/shell/cam_bar.cpp src/shell/cam_bar.h
        src/shell/cam_job.cpp src/shell/cam_job.h src/shell/cam_mode.cpp src/shell/cam_mode.h src/shell/read_soon.h src/shell/focus_tip.cpp src/shell/focus_tip.h
        src/shell/setup_panel.cpp src/shell/setup_panel.h src/shell/setup_sheet.cpp src/shell/setup_sheet.h src/shell/setup_sheet_dialog.cpp src/shell/setup_sheet_dialog.h
        src/shell/board_import_panel.cpp src/shell/board_import_panel.h src/shell/height_choice.cpp src/shell/height_choice.h src/shell/height_dialog.cpp src/shell/height_dialog.h src/shell/height_grid.cpp src/shell/height_grid.h src/shell/height_work.cpp src/shell/height_work.h src/shell/isolation_panel.cpp src/shell/isolation_panel.h src/shell/gap_layer.cpp src/shell/gap_layer.h src/shell/board_work.cpp src/shell/board_work.h
        src/shell/mill_work.cpp src/shell/mill_work.h src/shell/board_mill_box.cpp src/shell/board_mill_box.h src/shell/board_source.cpp src/shell/board_source.h src/shell/place_list.cpp src/shell/place_list.h
        src/shell/setup_work.cpp src/shell/setup_work.h src/shell/turn_layer.cpp src/shell/turn_layer.h src/shell/turn_picture.cpp src/shell/turn_picture.h
        src/shell/job_overview.cpp src/shell/job_overview.h src/shell/job_panel.cpp src/shell/job_panel.h
        src/shell/cam_post.cpp src/shell/cam_post.h src/shell/post_report.cpp src/shell/post_report.h src/shell/posted_files.cpp src/shell/posted_files.h src/shell/post_dialog.cpp src/shell/post_dialog.h src/shell/post_desk.cpp src/shell/post_desk.h
        src/shell/cam_simulation.cpp src/shell/cam_simulation.h src/shell/simulated_job.cpp src/shell/simulated_job.h src/shell/simulation_bar.cpp src/shell/simulation_bar.h src/shell/simulation_desk.cpp src/shell/simulation_desk.h
        src/shell/simulation_layer.cpp src/shell/simulation_layer.h src/shell/simulation_panel.cpp src/shell/simulation_panel.h src/shell/simulation_player.cpp src/shell/simulation_player.h
        src/shell/machine_setup.cpp src/shell/machine_setup.h src/shell/setup_field.cpp src/shell/setup_field.h src/shell/air_cut_page.cpp src/shell/air_cut_page.h src/shell/machine_setup_dialog.cpp src/shell/machine_setup_dialog.h src/shell/machine_desk.cpp src/shell/machine_desk.h
        src/shell/machine_library.cpp src/shell/machine_library.h src/shell/setup_tree.cpp src/shell/setup_tree.h src/shell/zero_field.cpp src/shell/zero_field.h
        src/shell/add_board_dialog.cpp src/shell/add_board_dialog.h src/shell/board_mode.cpp src/shell/board_mode_assist.cpp src/shell/board_mode_breadboard.cpp src/shell/board_mode_case.cpp src/shell/board_mode_edit.cpp src/shell/board_mode_jumpers.cpp src/shell/board_mode_linked.cpp src/shell/board_mode_promote.cpp src/shell/board_mode_views.cpp src/shell/board_mode_wires.cpp src/shell/board_mode.h src/shell/board_page.cpp src/shell/board_page.h src/shell/board_panel.cpp src/shell/board_panel.h src/shell/promote_dialog.cpp src/shell/promote_dialog.h
        src/shell/board_drawing.h src/shell/board_paper.cpp src/shell/board_paper.h src/shell/board_paper_case.cpp src/shell/board_paper_draw.cpp src/shell/board_paper_input.cpp src/shell/board_paper_jumpers.cpp src/shell/board_paper_shared.h src/shell/board_paper_holes.cpp src/shell/board_paper_mark.cpp src/shell/board_paper_wires.cpp src/shell/hole_sheet.cpp src/shell/hole_sheet.h src/shell/proto_fields.cpp src/shell/proto_fields.h src/shell/wire_fields.cpp src/shell/wire_fields.h src/shell/jumper_fields.cpp src/shell/jumper_fields.h src/shell/proto_types.cpp src/shell/proto_types.h
        src/shell/case_keeping.cpp src/shell/case_keeping.h src/shell/board_rules_fields.cpp src/shell/board_rules_fields.h src/shell/board_words.cpp src/shell/board_words.h
        src/shell/circuit_mark.h src/shell/circuit_panel.cpp src/shell/circuit_panel.h src/shell/circuit_views.cpp src/shell/circuit_views.h src/shell/schematic_paper.cpp src/shell/schematic_paper.h
        src/shell/circuit_tool.cpp src/shell/circuit_tool.h src/shell/loose_wires.cpp src/shell/loose_wires.h
        src/shell/paste_pins_dialog.cpp src/shell/paste_pins_dialog.h src/shell/pin_map_mode.cpp src/shell/pin_map_mode.h
        src/shell/measure_table.cpp src/shell/measure_table.h src/shell/mounting_plate_mode.cpp src/shell/mounting_plate_mode.h
        src/shell/enclosure_mode.cpp src/shell/enclosure_mode.h src/shell/enclosure_panel.cpp src/shell/enclosure_panel.h src/shell/port_rows.cpp src/shell/port_rows.h
        src/shell/cap_section.cpp src/shell/cap_section.h src/shell/cutout_mode.cpp src/shell/cutout_mode.h src/shell/cutout_panel.cpp src/shell/cutout_panel.h
        src/shell/mounting_plate_panel.cpp src/shell/mounting_plate_panel.h src/shell/reference_board_mode.cpp src/shell/reference_board_mode.h
        src/shell/reference_board_panel.cpp src/shell/reference_board_panel.h src/shell/board_photo_dialog.cpp src/shell/board_photo_dialog.h
        src/shell/photo_canvas.cpp src/shell/photo_canvas.h src/shell/photo_canvas_input.cpp src/shell/photo_file.cpp src/shell/photo_file.h src/shell/photo_system.h src/shell/picture_bytes.cpp src/shell/picture_bytes.h
        src/shell/module_check_mode.cpp src/shell/module_check_mode.h
        src/shell/module_check_panel.cpp src/shell/module_check_panel.h
        src/shell/module_check_words.cpp src/shell/module_check_words.h src/shell/battery_points.cpp src/shell/battery_points.h
        src/shell/pin_map_panel.cpp src/shell/pin_map_panel.h src/shell/pin_words.cpp src/shell/pin_words.h src/shell/preset_row.cpp src/shell/preset_row.h
        src/shell/table_below.cpp src/shell/table_below.h src/shell/wiring_mode.cpp src/shell/wiring_mode.h src/shell/wiring_panel.cpp src/shell/wiring_panel.h
        src/shell/cable_panel.cpp src/shell/cable_panel.h
        src/shell/cut_list_mode.cpp src/shell/cut_list_mode.h src/shell/cut_list_page.cpp src/shell/cut_list_page.h src/shell/cut_list_panel.cpp src/shell/cut_list_panel.h
        src/shell/cut_tables.cpp src/shell/cut_tables.h src/shell/lumber_order_page.cpp src/shell/lumber_order_page.h
        src/shell/sheet_layout_drawing.cpp src/shell/sheet_layout_drawing.h src/shell/sheet_layout_page.cpp src/shell/sheet_layout_page.h
        src/shell/stock_list.cpp src/shell/stock_list.h src/shell/stock_mode.cpp src/shell/stock_mode.h src/shell/stock_panel.cpp src/shell/stock_panel.h
        src/shell/stock_picture.cpp src/shell/stock_picture.h
        src/shell/library_parts.cpp src/shell/library_parts.h src/shell/library_details.cpp src/shell/library_details.h src/shell/library_space.cpp src/shell/library_space.h src/shell/space_approval.cpp src/shell/space_approval.h src/shell/flow_layout.cpp src/shell/flow_layout.h src/shell/library_review.cpp src/shell/library_review.h src/shell/library_suggestions.cpp src/shell/library_suggestions.h src/shell/publish_dialog.cpp src/shell/publish_dialog.h src/shell/measure_plate_dialog.cpp src/shell/measure_plate_dialog.h src/shell/plate_picture.cpp src/shell/plate_picture.h src/shell/numbered_measures.cpp src/shell/numbered_measures.h src/shell/measured_part.cpp src/shell/measured_part.h src/shell/display_picture.cpp src/shell/display_picture.h src/shell/measure_display_dialog.cpp src/shell/measure_display_dialog.h
        src/shell/apart_reader.cpp src/shell/apart_reader.h src/shell/dimension_tool.cpp src/shell/dimension_tool.h src/shell/drawing_bar.cpp src/shell/drawing_bar.h
        src/shell/section_tool.cpp src/shell/section_tool.h src/shell/sheet_cuts.cpp src/shell/sheet_cuts.h
        src/shell/sheet_dimensions.cpp src/shell/sheet_dimensions.h src/shell/sheet_drawing.cpp src/shell/sheet_drawing.h
        src/shell/hole_tool.cpp src/shell/hole_tool.h src/shell/sheet_holes.cpp src/shell/sheet_holes.h src/shell/sheet_symbols.cpp src/shell/sheet_symbols.h
        src/shell/face_tool.cpp src/shell/face_tool.h src/shell/geometric_panel.cpp src/shell/geometric_panel.h src/shell/symbol_properties.cpp src/shell/symbol_properties.h
        src/shell/sheet_edges.cpp src/shell/sheet_edges.h src/shell/sheet_import.cpp src/shell/sheet_import.h
        src/shell/sheet_pdf.cpp src/shell/sheet_pdf.h src/shell/pdf_dialog.cpp src/shell/pdf_dialog.h
        src/shell/page_preview.cpp src/shell/page_preview.h src/shell/file_saving.cpp src/shell/file_saving.h
        src/shell/page_printing.cpp src/shell/page_printing.h src/shell/plan_pages.cpp src/shell/plan_pages.h src/shell/plan_set_dialog.cpp src/shell/plan_set_dialog.h src/shell/plan_thumbnails.cpp src/shell/plan_thumbnails.h src/shell/turning_template_dialog.cpp src/shell/turning_template_dialog.h
        src/shell/turned_parts.cpp src/shell/turned_parts.h
        src/shell/turning_template_drawing.cpp src/shell/turning_template_drawing.h
        src/shell/drawing_mode.cpp src/shell/drawing_mode.h src/shell/drawing_page.cpp src/shell/drawing_page.h
        src/shell/new_sheet_dialog.cpp src/shell/new_sheet_dialog.h src/shell/sheet_paper.cpp src/shell/sheet_paper.h
        src/shell/model_selection_mode.cpp src/shell/model_selection_mode.h src/shell/floating_card.cpp src/shell/floating_card.h
        src/shell/model_operation_mode.cpp src/shell/model_operation_mode.h
        src/shell/parameters_mode.cpp src/shell/parameters_mode.h src/shell/region_pick.cpp src/shell/region_pick.h
        src/shell/shape_mode.cpp src/shell/shape_mode.h src/shell/revolve_axes.cpp src/shell/revolve_axes.h src/shell/shape_panel.cpp src/shell/shape_panel.h src/shell/shape_ghost.cpp src/shell/shape_ghost.h
        src/shell/edges_mode.cpp src/shell/edges_mode.h src/shell/edges_panel.cpp src/shell/edges_panel.h
        src/shell/hole_mode.cpp src/shell/hole_mode.h src/shell/hole_panel.cpp src/shell/hole_panel.h src/shell/hole_panel_sizes.cpp src/shell/widget_forwards.h
        src/shell/section_view.cpp src/shell/section_view.h src/shell/shell_mode.cpp src/shell/shell_mode.h src/shell/shell_panel.cpp src/shell/shell_panel.h
        src/shell/edge_pick.cpp src/shell/edge_pick.h src/shell/panel_status.cpp src/shell/panel_status.h src/shell/edge_profile_mode.cpp src/shell/edge_profile_mode.h src/shell/edge_profile_panel.cpp src/shell/edge_profile_panel.h
        src/shell/split_mode.cpp src/shell/split_mode.h src/shell/split_panel.cpp src/shell/split_panel.h
        src/shell/printer_profiles.cpp src/shell/printer_profiles.h src/shell/printer_dialog.cpp src/shell/printer_dialog.h
        src/shell/bed_line.cpp src/shell/bed_line.h src/shell/filament_panel.cpp src/shell/filament_panel.h src/shell/print_colours.cpp src/shell/print_colours.h src/shell/orient_panel.cpp src/shell/orient_panel.h src/shell/plate_strip.cpp src/shell/plate_strip.h src/shell/print_meshes.cpp src/shell/print_meshes.h src/shell/print_prep.cpp src/shell/print_prep.h src/shell/print_supports.cpp src/shell/print_supports.h src/shell/warning_sign.cpp src/shell/warning_sign.h
        src/shell/export_job.cpp src/shell/export_job.h src/shell/export_preview.cpp src/shell/export_preview.h
        src/shell/export_choices.cpp src/shell/export_choices.h src/shell/form_rows.cpp src/shell/form_rows.h
        src/shell/export_dialog.cpp src/shell/export_dialog.h src/shell/export_mode.cpp src/shell/export_mode.h
        src/shell/cutting_job.cpp src/shell/cutting_job.h src/shell/cutting_preview.cpp src/shell/cutting_preview.h
        src/shell/cutting_dialog.cpp src/shell/cutting_dialog.h
        src/shell/body_meshes.h src/shell/variant_pictures.cpp src/shell/variant_pictures.h src/shell/variants_page.cpp src/shell/variants_page.h src/shell/variants_show.cpp src/shell/variants_show.h
        src/shell/batch_export.cpp src/shell/batch_export.h src/shell/batch_export_dialog.cpp src/shell/batch_export_dialog.h
        src/shell/process_export.cpp src/shell/process_export.h src/shell/process_export_dialog.cpp src/shell/process_export_dialog.h
        src/shell/import_reader.cpp src/shell/import_reader.h src/shell/linked_boards.cpp src/shell/linked_boards.h src/shell/link_texts.cpp src/shell/link_texts.h src/shell/link_chip.cpp src/shell/link_chip.h
        src/shell/linked_banner.cpp src/shell/linked_banner.h src/shell/linked_panel.cpp src/shell/linked_panel.h src/shell/import_dialog.cpp src/shell/import_dialog.h
        src/shell/imported_bodies.cpp src/shell/imported_bodies.h src/shell/move_reference_dialog.cpp src/shell/move_reference_dialog.h
        src/shell/import_mode.cpp src/shell/import_mode.h src/shell/circuit_export_mode.cpp src/shell/circuit_export_mode.h
        src/shell/fit_mode.cpp src/shell/fit_mode.h src/shell/fit_panel.cpp src/shell/fit_panel.h
        src/shell/interface_mode.cpp src/shell/interface_mode.h src/shell/interface_panel.cpp src/shell/interface_panel.h
        src/shell/print_feature_mode.cpp src/shell/print_feature_mode.h src/shell/print_feature_panel.cpp src/shell/print_feature_panel.h
        src/shell/pattern_mode.cpp src/shell/pattern_mode.h src/shell/pattern_panel.cpp src/shell/pattern_panel.h
        src/shell/preview_ghost.cpp src/shell/preview_ghost.h src/shell/translations.cpp src/shell/translations.h)
    if(APPLE)
        enable_language(OBJCXX)
        target_sources(hackcad_shell PRIVATE src/shell/native_window.mm src/shell/credential_store_mac.cpp src/shell/photo_system_mac.mm)
        target_link_libraries(hackcad_shell PRIVATE "-framework AppKit" "-framework QuartzCore" "-framework Security"
            "-framework CoreFoundation" "-framework CoreGraphics" "-framework ImageIO")
    else()
        target_sources(hackcad_shell PRIVATE src/shell/native_window.cpp src/shell/photo_system_none.cpp)
    endif()
    # The token of tester reports in the system's credential store (R-APP-014 C1); libsecret only through dlopen.
    if(WIN32)
        target_sources(hackcad_shell PRIVATE src/shell/credential_store_windows.cpp)
        target_link_libraries(hackcad_shell PRIVATE advapi32)
    elseif(NOT APPLE)
        target_sources(hackcad_shell PRIVATE src/shell/credential_store_linux.cpp)
        target_link_libraries(hackcad_shell PRIVATE ${CMAKE_DL_LIBS})
    endif()
    # The build number is that of the automatic build, which sets GITHUB_RUN_NUMBER; empty for one made by hand.
    set(HACKCAD_BUILD_NUMBER "$ENV{GITHUB_RUN_NUMBER}" CACHE STRING "The build number that problem reports name")
    set_source_files_properties(src/shell/report_details.cpp PROPERTIES COMPILE_DEFINITIONS
        "HACKCAD_VERSION=\"${HACKCAD_VERSION}\";HACKCAD_BUILD=\"${HACKCAD_BUILD_NUMBER}\"")
    set_target_properties(hackcad_shell PROPERTIES AUTOMOC ON)
    target_include_directories(hackcad_shell PUBLIC src/shell) # not src/: the core is private
    target_link_libraries(hackcad_shell PUBLIC Qt6::Widgets Qt6::Network Qt6::PrintSupport hackcad_core hackcad_renderer hackcad_report
        PRIVATE hackcad_warnings)

    qt_add_executable(HackCAD src/shell/main.cpp)
    target_link_libraries(HackCAD PRIVATE hackcad_shell hackcad_warnings)
    set_source_files_properties(src/shell/main.cpp PROPERTIES COMPILE_DEFINITIONS "HACKCAD_VERSION=\"${HACKCAD_VERSION}\"")
    include(cmake/HackCADPackage.cmake) # what tools/package.py needs to make the release package (R-APP-910)
    # The English source for translators (R-APP-027 C1): with Qt's Linguist tools installed, the target hackcad_translations writes
    # every text of the shell into translations/hackcad_en.ts, which a translator copies to hackcad_<code>.ts and fills in Qt
    # Linguist. Optional: the app reads .ts files itself, so a build without these tools (vcpkg has only qtbase) loses nothing.
    find_package(Qt6 QUIET COMPONENTS LinguistTools)
    if(Qt6LinguistTools_FOUND)
        qt_add_lupdate(TS_FILES translations/hackcad_en.ts SOURCE_TARGETS hackcad_shell HackCAD
            LUPDATE_TARGET hackcad_translations NO_GLOBAL_TARGET OPTIONS -no-obsolete -locations none)
    endif()
endif()

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
