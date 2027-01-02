---
id: A-API-1
title: C interface
status: active
version: pending
rev: 25
page: ARCH.1
slot: elements
order: 1
level: component
realizes: [F-APP-1, F-APP-2]
hash: 16e50ee4bd57
refs: [A-ASM-1, A-CAM-1, A-CAM-2, A-CAM-3, A-DOC-1, A-DRW-1, A-ELEC-1, A-ELEC-2, A-EVAL-1, A-FILE-1, A-HELP-1, A-LIB-1, A-MOT-1, A-PRM-1, A-PROF-1, A-PRT-1, A-RPT-1, A-SOLV-1, A-WOOD-1, A-XCH-1]
---

P1: provides: document lifecycle — `hc_create`, `hc_destroy`, `hc_new`, `hc_open`, `hc_save`, `hc_close`
P2: provides: `hc_execute` — runs one schema-valid command (JSON) and returns a status and the new document revision
P3: provides: `hc_poll_events` — returns the events queued since the last call, in order, each with its document revision
P4: provides: `hc_fetch_mesh` — triangles, normals, face names and edge polylines of one body at a given revision and quality
P5: provides: `hc_query` — read-only views as JSON: model tree, history, parameters, constraints, warnings, tables and toolpaths
P6: provides: `hc_take_export`, `hc_make_export`, `hc_export_mesh`, `hc_plan_export`, `hc_write_export` and `hc_free_export` — take the shapes of bodies as they are, and then on any thread without the context make and check their triangles, give them to draw, tell the files with their sizes, and write the files, all or none, with progress and a way to stop; and `hc_read_import`, `hc_pack_import`, `hc_open_import`, `hc_report_import`, `hc_import_mesh`, `hc_import_command` and `hc_free_import` — read a file on any thread without the context, with progress and a way to stop, hand the result from one process to another as text, tell what it has, give it to draw, and give the arguments of the command `import`
P7: provides: the schema of all commands and events, with its version number, as one JSON Schema file beside the header, `hc_schema.json`; queries join it with `hc_query`
P8: provides: `hc_app_name` — the app's name, for window titles
P9: provides: `hc_last_error` — the reason of the last failed call in plain words, and `hc_free_mesh` — gives back a fetched mesh
P10: provides: `hc_undo` and `hc_redo` — take back and bring back one step, or report that there is none
P11: provides: `hc_schema_version` — the version of the schema, which is also the `schema` field of every command and event
P12: provides: `hc_open_newer` and `hc_newer_app_version` — open a file of a newer HackCAD after the member agreed, and name that version
P13: provides: `hc_use_recovery`, `hc_tick` and `hc_get_save_state` — where recovery data goes, the beat that starts recovery copies, and what the status bar shows
P14: provides: `hc_list_recoverable`, `hc_restore` and `hc_discard_recovery` — the projects that a crash left behind
P15: provides: `hc_load_profiles`, `hc_profiles_text` and `hc_free_profiles` — read the project types and tool sets of the app and of a space's folder, give them as JSON and free them; they belong to no context
P16: provides: `hc_new_of_type`, `hc_new_project`, `hc_get_project` and `hc_get_outline` — start a project of a type with a name and tool sets, and tell its type, units, tool sets, parts and features
P17: provides: `hc_show_length`, `hc_read_length`, `hc_show_area`, `hc_measure_face` and `hc_measure_edge` — write and read lengths and areas in the units of the project, and measure a face or an edge of a body
U1: uses A-DOC-1 — runs commands, undo and redo on the open document
U2: uses A-EVAL-1 — starts rebuild and preview jobs and reads shapes and meshes
U3: uses A-FILE-1 — opens, saves and recovers projects
U4: uses A-PRM-1 — parameter list, autocomplete and uses
U5: uses A-SOLV-1 — constraint, freedom and conflict views while sketching
U6: uses A-PROF-1 — lists type, printer and machine profiles
U7: uses A-LIB-1 — library search and insert
U8: uses A-XCH-1 — runs imports and exports
U9: uses A-DRW-1 — drawing sheets
U10: uses A-PRT-1 — print preparation
U11: uses A-WOOD-1 — cut list, layout and plans
U12: uses A-ASM-1 — joints, interference and BOM
U13: uses A-MOT-1 — links, drives and studies
U14: uses A-CAM-1 — jobs and toolpaths
U15: uses A-CAM-2 — simulation frames and warnings
U16: uses A-CAM-3 — posting G-code
U17: uses A-ELEC-1 — netlist, boards and wiring
U18: uses A-ELEC-2 — automatic layout and routing
U19: uses A-HELP-1 — hints, error coach and tutorial state
U20: uses A-RPT-1 — builds and sends problem reports
P18: provides: `hc_on_rebuild` and `hc_wait_rebuild` — wake the thread of a shell when a rebuild has news, and wait for a rebuild up to a given time, for callers without a window
P20: provides: `hc_fetch_shape_mesh` — the mesh of a shape that a view named by its key, on any thread and without a context, for the pictures of the steps of a part
P21: provides: `hc_request_preview`, `hc_take_preview` and `hc_cancel_preview` — ask for the ghost of what a command would make, computed beside the rebuild and announced by the event `preview_ready`, take it once with its mesh, and drop what waits; they change neither the document, its revision nor its undo list, and `HC_NOTHING_TO_DO` answers a command that makes no step with a shape
P22: provides: `hc_execute_later` and `hc_request_rebuild` — run a command as `hc_execute` does but leave the rebuild it calls for waiting, until `hc_request_rebuild`, the next call that changes the document or `hc_wait_rebuild`, so that each move of a drag in an open sketch is drawn at once and the model is rebuilt when the pointer rests or the drag ends
P19: provides: `hc_query_apart`, `hc_read_apart` and `hc_free_apart` — take what a slow view needs of the document as it is, read it on any thread with a way to stop it early (`HC_STOPPED`), and free it; the context goes on meanwhile
P23: provides: `hc_load_printers`, `hc_printers_text`, `hc_free_printers` and `hc_save_printer` — read the printer profiles of the app, the space and the member, give them as JSON and free them; save the member's own changed copy of a printer; they belong to no context
P24: provides: `hc_load_library`, `hc_library_text`, `hc_free_library`, `hc_search_library`, `hc_library_details` and `hc_library_mesh` — the parts of the library with the refused files named, the parts found by words on the shown shelves, the settings of a part at a size, and its triangles; they belong to no context
P25: provides: `hc_load_cut_profiles`, `hc_cut_profiles_text` and `hc_free_cut_profiles` — read the cutting profiles of the app and the space as JSON and free them; they belong to no context
P26: provides: `hc_take_cutting`, `hc_check_cutting`, `hc_close_cutting_gaps`, `hc_write_cutting` and `hc_free_cutting` — take the contours of a flat face or a sketch, check them with the operations and the kerf, close gaps with straight lines, write the DXF or SVG file, and free the contours; the model is not changed
P27: provides: `hc_export_circuit` — write the project's circuit as a JSON file, all or none, `HC_NOTHING_TO_DO` when it has no parts
P28: provides: `hc_load_stock`, `hc_stock_text`, `hc_free_stock` and `hc_change_stock_library` — read the lumber and sheet goods of the app, the space and the member as JSON and free them, and keep other sizes or a new stock in the library of the member or the space; they belong to no context
P29: provides: `hc_take_process_export`, `hc_plan_process_export`, `hc_write_process_export` and `hc_free_process_export` — take the bodies that are made, grouped by process, and then on any thread without the context tell the groups with their files and what cannot be written, and write them into a folder per process, with a way to stop
P30: provides: `hc_load_saw_profiles`, `hc_saw_profiles_text` and `hc_free_saw_profiles` — read the saw profiles of the app and the space as JSON, on any thread, and free them; they belong to no context
P31: provides: `hc_read_library`, `hc_request_library`, `hc_change_space_library` and `hc_space_library_answer` — the space library with its requests and earlier versions, and changes to it; they belong to no context
P32: provides: `hc_read_samples`, `hc_change_samples`, `hc_publish_sample`, `hc_sample_offer`, `hc_new_from_sample` and `hc_new_from_starter` — the sample projects and templates: list, approve, publish and open them
P33: provides: `hc_messages` — the texts that answers carry by ID, with their values, as the source of the translations
P34: provides: `hc_read_depths`, `hc_take_pixels`, `hc_open_depths`, `hc_get_depths`, `hc_grey_of_depths`, `hc_write_depths` and `hc_free_depths` — read a PNG or TIFF picture as a depth picture with progress and a way to stop, take the pixels of one that the shell unpacked, open one from its kept text, give its text, a report and a small grey picture, and write it as PNG with 16 bits; they belong to no context and may run on any thread, one at a time for one depth picture
K1: Every function MUST have C linkage and use only C types; no C++ type, Qt type or kernel type crosses the interface
K2: A C++ exception MUST NOT cross the interface; a failure is returned as a status code with a plain-language message
K3: The interface MUST NOT expose B-rep shapes or kernel handles; shells receive only meshes, polylines and JSON
K4: Every command, event and query MUST validate against the published schema, and the schema version MUST change when a message changes shape
K5: `hc_execute` MUST NOT block on a geometry rebuild; the result is announced by an event. Only a command that names a face or an edge of a body waits for one, for at most 100 ms, and then returns `HC_BUSY`
K6: All functions for one context MUST be called from one thread; the core does its own threading behind them
