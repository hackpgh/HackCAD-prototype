---
title: "Architecture elements"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: ARCH.1
---

# Architecture elements

The components of the app and how they depend on each other. The shells are thin: every rule lives in the core, behind the C interface.

```mermaid
flowchart LR
  A_API_1["C interface<br/><small>A-API-1 · component</small>"]
  A_ASM_1["Assembly and joint solver<br/><small>A-ASM-1 · component</small>"]
  A_BLD_1["Build, CI and packaging<br/><small>A-BLD-1 · component</small>"]
  A_CAM_1["Toolpath engine<br/><small>A-CAM-1 · component</small>"]
  A_CAM_2["Stock simulation<br/><small>A-CAM-2 · component</small>"]
  A_CAM_3["G-code post<br/><small>A-CAM-3 · component</small>"]
  A_DOC_1["Document store and command log<br/><small>A-DOC-1 · component</small>"]
  A_DRW_1["Drawing engine<br/><small>A-DRW-1 · component</small>"]
  A_ELEC_1["Netlist and board model<br/><small>A-ELEC-1 · component</small>"]
  A_ELEC_2["Automatic layout and routing<br/><small>A-ELEC-2 · component</small>"]
  A_EVAL_1["Feature evaluator and cache<br/><small>A-EVAL-1 · component</small>"]
  A_FILE_1["Project file format<br/><small>A-FILE-1 · component</small>"]
  A_HELP_1["Hints, error coach and tutorial engine<br/><small>A-HELP-1 · component</small>"]
  A_KERN_1["Kernel adapter<br/><small>A-KERN-1 · component</small>"]
  A_LIB_1["Component library<br/><small>A-LIB-1 · component</small>"]
  A_MOT_1["Motion links and studies<br/><small>A-MOT-1 · component</small>"]
  A_NAME_1["Persistent naming<br/><small>A-NAME-1 · component</small>"]
  A_PRM_1["Parameter engine<br/><small>A-PRM-1 · component</small>"]
  A_PROF_1["Type, printer and machine profiles<br/><small>A-PROF-1 · component</small>"]
  A_PRT_1["Print preparation<br/><small>A-PRT-1 · component</small>"]
  A_REND_1["Viewport renderer<br/><small>A-REND-1 · container</small>"]
  A_RPT_1["Problem report sink<br/><small>A-RPT-1 · component</small>"]
  A_SOLV_1["Sketch solver<br/><small>A-SOLV-1 · component</small>"]
  A_TEST_1["Acceptance test harness<br/><small>A-TEST-1 · component</small>"]
  A_UI_1["Qt desktop shell<br/><small>A-UI-1 · container</small>"]
  A_WOOD_1["Woodworking<br/><small>A-WOOD-1 · component</small>"]
  A_XCH_1["Importers and exporters<br/><small>A-XCH-1 · component</small>"]
  A_API_1 -->|"runs commands, undo and redo on the…"| A_DOC_1
  A_API_1 -->|"starts rebuild and preview jobs and…"| A_EVAL_1
  A_API_1 -->|"opens, saves and recovers projects"| A_FILE_1
  A_API_1 -->|"parameter list, autocomplete and uses"| A_PRM_1
  A_API_1 -->|"constraint, freedom and conflict views…"| A_SOLV_1
  A_API_1 -->|"lists type, printer and machine profiles"| A_PROF_1
  A_API_1 -->|"library search and insert"| A_LIB_1
  A_API_1 -->|"runs imports and exports"| A_XCH_1
  A_API_1 -->|"drawing sheets"| A_DRW_1
  A_API_1 -->|"print preparation"| A_PRT_1
  A_API_1 -->|"cut list, layout and plans"| A_WOOD_1
  A_API_1 -->|"joints, interference and BOM"| A_ASM_1
  A_API_1 -->|"links, drives and studies"| A_MOT_1
  A_API_1 -->|"jobs and toolpaths"| A_CAM_1
  A_API_1 -->|"simulation frames and warnings"| A_CAM_2
  A_API_1 -->|"posting G-code"| A_CAM_3
  A_API_1 -->|"netlist, boards and wiring"| A_ELEC_1
  A_API_1 -->|"automatic layout and routing"| A_ELEC_2
  A_API_1 -->|"hints, error coach and tutorial state"| A_HELP_1
  A_API_1 -->|"builds and sends problem reports"| A_RPT_1
  A_ASM_1 -->|"assembly commands and the reference…"| A_DOC_1
  A_ASM_1 -->|"shapes of the parts"| A_EVAL_1
  A_ASM_1 -->|"interference and distance"| A_KERN_1
  A_ASM_1 -->|"only the look and the words of the…"| A_SOLV_1
  A_ASM_1 -->|"connectors and footprints of library…"| A_LIB_1
  A_BLD_1 -->|"the app that is built and packaged"| A_UI_1
  A_CAM_1 -->|"job, setup and operation commands"| A_DOC_1
  A_CAM_1 -->|"the finished and as-cast shapes and…"| A_EVAL_1
  A_CAM_1 -->|"face outlines, sections and surface…"| A_KERN_1
  A_CAM_1 -->|"machine limits, tool library and presets"| A_PROF_1
  A_CAM_1 -->|"copper, drill and outline layers, and…"| A_ELEC_1
  A_CAM_1 -->|"copper layers imported from SVG or DXF"| A_XCH_1
  A_CAM_2 -->|"toolpaths, stock and setups"| A_CAM_1
  A_CAM_2 -->|"travel, feeds and tool geometry"| A_PROF_1
  A_CAM_3 -->|"moves, tools and setups"| A_CAM_1
  A_CAM_3 -->|"the simulation result that allows…"| A_CAM_2
  A_CAM_3 -->|"travel, tool-change method and dialect…"| A_PROF_1
  A_CAM_3 -->|"layout of the setup sheet"| A_DRW_1
  A_DOC_1 -->|"appends each committed command to the…"| A_FILE_1
  A_DOC_1 -->|"checks expressions, names and parameter…"| A_PRM_1
  A_DRW_1 -->|"hidden lines and section cuts"| A_KERN_1
  A_DRW_1 -->|"shapes, hole features and model…"| A_EVAL_1
  A_DRW_1 -->|"sheet commands and document properties"| A_DOC_1
  A_ELEC_1 -->|"electronics commands"| A_DOC_1
  A_ELEC_1 -->|"registers board and enclosure feature…"| A_EVAL_1
  A_ELEC_1 -->|"electronic parts, footprints and proto…"| A_LIB_1
  A_ELEC_1 -->|"milling bit limits that set trace width…"| A_PROF_1
  A_ELEC_1 -->|"part positioning constraints and case…"| A_ASM_1
  A_ELEC_1 -->|"steps per mm, steps per degree and…"| A_MOT_1
  A_ELEC_1 -->|"1:1 build sheet and schematic graphics"| A_DRW_1
  A_ELEC_1 -->|"STEP import when a KiCad file cannot be…"| A_XCH_1
  A_ELEC_2 -->|"netlist, boards, rules and design check"| A_ELEC_1
  A_ELEC_2 -->|"which directions each part is free to…"| A_ASM_1
  A_EVAL_1 -->|"reads the document snapshot and…"| A_DOC_1
  A_EVAL_1 -->|"every shape operation and tessellation"| A_KERN_1
  A_EVAL_1 -->|"names new faces and edges and resolves…"| A_NAME_1
  A_EVAL_1 -->|"solved sketches as input to features"| A_SOLV_1
  A_EVAL_1 -->|"parameter values and yes/no conditions"| A_PRM_1
  A_EVAL_1 -->|"optional shape cache stored in the…"| A_FILE_1
  A_HELP_1 -->|"the model state that conditions test"| A_DOC_1
  A_HELP_1 -->|"feature failures and lost references"| A_EVAL_1
  A_HELP_1 -->|"conflicts and free directions in a…"| A_SOLV_1
  A_HELP_1 -->|"the tutorial and guided defaults of a…"| A_PROF_1
  A_LIB_1 -->|"inserts through commands"| A_DOC_1
  A_LIB_1 -->|"builds a template at a chosen size and…"| A_EVAL_1
  A_LIB_1 -->|"reads template files and stores…"| A_FILE_1
  A_LIB_1 -->|"shelves per project type and the space…"| A_PROF_1
  A_LIB_1 -->|"the outline and edges of a built part…"| A_KERN_1
  A_MOT_1 -->|"joints, transforms and interference at…"| A_ASM_1
  A_MOT_1 -->|"registers gear, pulley and cam feature…"| A_EVAL_1
  A_MOT_1 -->|"commands for links, drives and studies"| A_DOC_1
  A_MOT_1 -->|"motors, pulleys, belts and lift hardware"| A_LIB_1
  A_NAME_1 -->|"operation history and geometric…"| A_KERN_1
  A_PRM_1 -->|"read-only printer and machine values"| A_PROF_1
  A_PROF_1 -->|"reads versioned JSON and keeps unknown…"| A_FILE_1
  A_PRT_1 -->|"bounding boxes and tessellation"| A_KERN_1
  A_PRT_1 -->|"the bodies to print"| A_EVAL_1
  A_PRT_1 -->|"build volume, slots and limits of the…"| A_PROF_1
  A_REND_1 -->|"meshes, edge polylines, overlays and…"| A_API_1
  A_TEST_1 -->|"the window it drives"| A_UI_1
  A_TEST_1 -->|"the state it checks"| A_API_1
  A_TEST_1 -->|"viewport pixels for captures"| A_REND_1
  A_TEST_1 -->|"test programs and CI"| A_BLD_1
  A_UI_1 -->|"commands, events and queries"| A_API_1
  A_UI_1 -->|"the viewport and off-screen pictures"| A_REND_1
  A_WOOD_1 -->|"registers and evaluates woodworking…"| A_EVAL_1
  A_WOOD_1 -->|"registers woodworking commands"| A_DOC_1
  A_WOOD_1 -->|"lumber and sheet stock with actual sizes"| A_LIB_1
  A_WOOD_1 -->|"saw kerf and grain defaults"| A_PROF_1
  A_WOOD_1 -->|"quantities of placed parts"| A_ASM_1
  A_WOOD_1 -->|"plan pages and 1:1 templates"| A_DRW_1
  A_WOOD_1 -->|"overlaps, distances and the shapes of…"| A_KERN_1
  A_XCH_1 -->|"tessellation, STEP and face outlines"| A_KERN_1
  A_XCH_1 -->|"sheets as flat graphics"| A_DRW_1
  A_XCH_1 -->|"plates, placement and filament slots…"| A_PRT_1
```

#### A-API-1 — C interface

The only door into the core. Every shell (the Qt app now, the iPad slices and the web version after 1.0) calls the same C functions in the same process: commands go in, events and meshes come out, all described by one versioned schema (SRC-15#p42-43, SRC-17#p7). Shells never see a B-rep shape, so a shell can be replaced without touching geometry code.

A shell includes one header, `hackcad/hc_api.h`, and every function starts with `hc_`. That header includes two more: `hackcad/hc_depths.h` declares the functions for depth pictures (#98), and `hackcad/hc_library.h` declares the functions of the printer profiles, the parts library, the space library and the samples, with their handles and the types both headers use (`hc_status`, `hc_context`, `hc_mesh`), so that each of them compiles on its own, as C and as C++; all other declarations are in `hc_api.h` (#355). Commands, events and queries are UTF-8 JSON described by `hc_schema.json` beside the header in the code repository. That file is built into the core, which checks every command against it; meshes are plain binary arrays, because they are large. Lengths cross the interface in millimetres and angles in degrees (assumed: the sources do not fix the interface units); a value the user typed also travels as its original expression, such as `3 in + 5 mm`.

Commands that only change intent return at once. Geometry is computed on the core's worker threads and announced later by events, so a shell polls events from its own loop, when the core has woken it, and never waits inside a call. Shapes, meshes and measures change for the caller only with those events. The contract tests call these functions directly and check every command and event against the schema (SRC-15#p59).

**As built.** `include/hackcad/` holds the three headers and the schema; `hc_wait_rebuild` and `hc_on_rebuild` are for callers that have no window or that must be woken. A test that gives a command naming a face or an edge after a command that changes the block calls `hc_wait_rebuild` first, since the command itself waits only the 100 ms of K5 and answers `HC_BUSY` on a slow machine (#274). Views are the read-only JSON queries behind `hc_query`, for instance `sketch_clash` and `sketch_rule` for conflicts, `rebuild` for the state of the steps and `sketch_face`, `sketch_projection` and `repair`, which are refused with `HC_BUSY` at once while a rebuild runs. A command that names a face or an edge of a body waits for the rebuild for up to 100 ms and is then refused the same way (K5). Neither list is kept in `hc_api.cpp`: each module says it in its own tables (#226), a view with a flag `needs_bodies` beside it in `views()`, a command with a function `needs_bodies` that is given its arguments as they were sent (`add_sketch` needs the bodies only `onto` a face or attached to one, `draw_shape` only `across` a face, `project_edges` and `relink_edge` always), and the schema test fails when a command whose rule takes a `face_name` or `edge_name`, or a view whose answer gives one, does not say so. `sketch` gives such names without the flag, since it gives the attachment of its sketch as it is written and its place as the bodies on the screen have it. The views that answer what a sketch command would do (`sketch_shape`, `sketch_edit`, `sketch_rule`, `sketch_clash`) work the formulas out and read the sketch in one shared opening, and answer with the same `problem` as the commands refuse with (#180). Each module offers its views as a table `views()` beside its commands, and the views of `hc_query` are joined from the modules listed in `src/core/modules.cpp` (#186); the tests take the views from that registry and each module's examples of its commands from `tests/core/examples/`, so neither keeps a list of names of its own. A view that takes seconds in a large sketch is read beside the window (#177): `hc_query_apart` takes a copy of the model as it is now (a snapshot that nothing changes) with the checked arguments, `hc_read_apart` reads it on the caller's thread of choice and asks a stop function as often as it can, and `hc_free_apart` gives it back. A module offers such views in its line of `modules.cpp` beside its other tables (`core::Module::apart`, joined by `apart_views_of()`, which refuses a name two modules both use, #226); the sketch module's table is `apart_views()` in `src/core/sketch/views.cpp`, so far `sketch_clash` (the card with its first way and `more` when there may be others) and `sketch_clash_ways` (all the ways, in the same order). The thread rule of K6 is kept, as the read touches no context.

**Functions without a context.** The printer, library, cutting-profile and cutting functions (P23 to P26, and those of the stock library, P28) work on their own handles and may be called on any thread, one at a time for one handle; `hc_export_circuit` (P27) takes the context. An audit found them missing from this list at the time they were built (#55, #71, #115); each belongs to the module named in its header comment, and this element only lists them.

**Level.** component · **Realizes.** F-APP-1, F-APP-2

| | Statement |
|---|---|
| P1 | provides: document lifecycle — `hc_create`, `hc_destroy`, `hc_new`, `hc_open`, `hc_save`, `hc_close` |
| P2 | provides: `hc_execute` — runs one schema-valid command (JSON) and returns a status and the new document revision |
| P3 | provides: `hc_poll_events` — returns the events queued since the last call, in order, each with its document revision |
| P4 | provides: `hc_fetch_mesh` — triangles, normals, face names and edge polylines of one body at a given revision and quality |
| P5 | provides: `hc_query` — read-only views as JSON: model tree, history, parameters, constraints, warnings, tables and toolpaths |
| P6 | provides: `hc_take_export`, `hc_make_export`, `hc_export_mesh`, `hc_plan_export`, `hc_write_export` and `hc_free_export` — take the shapes of bodies as they are, and then on any thread without the context make and check their triangles, give them to draw, tell the files with their sizes, and write the files, all or none, with progress and a way to stop; and `hc_read_import`, `hc_pack_import`, `hc_open_import`, `hc_report_import`, `hc_import_mesh`, `hc_import_command` and `hc_free_import` — read a file on any thread without the context, with progress and a way to stop, hand the result from one process to another as text, tell what it has, give it to draw, and give the arguments of the command `import` |
| P7 | provides: the schema of all commands and events, with its version number, as one JSON Schema file beside the header, `hc_schema.json`; queries join it with `hc_query` |
| P8 | provides: `hc_app_name` — the app's name, for window titles |
| P9 | provides: `hc_last_error` — the reason of the last failed call in plain words, and `hc_free_mesh` — gives back a fetched mesh |
| P10 | provides: `hc_undo` and `hc_redo` — take back and bring back one step, or report that there is none |
| P11 | provides: `hc_schema_version` — the version of the schema, which is also the `schema` field of every command and event |
| P12 | provides: `hc_open_newer` and `hc_newer_app_version` — open a file of a newer HackCAD after the member agreed, and name that version |
| P13 | provides: `hc_use_recovery`, `hc_tick` and `hc_get_save_state` — where recovery data goes, the beat that starts recovery copies, and what the status bar shows |
| P14 | provides: `hc_list_recoverable`, `hc_restore` and `hc_discard_recovery` — the projects that a crash left behind |
| P15 | provides: `hc_load_profiles`, `hc_profiles_text` and `hc_free_profiles` — read the project types and tool sets of the app and of a space's folder, give them as JSON and free them; they belong to no context |
| P16 | provides: `hc_new_of_type`, `hc_new_project`, `hc_get_project` and `hc_get_outline` — start a project of a type with a name and tool sets, and tell its type, units, tool sets, parts and features |
| P17 | provides: `hc_show_length`, `hc_read_length`, `hc_show_area`, `hc_measure_face` and `hc_measure_edge` — write and read lengths and areas in the units of the project, and measure a face or an edge of a body |
| U1 | uses A-DOC-1 — runs commands, undo and redo on the open document |
| U2 | uses A-EVAL-1 — starts rebuild and preview jobs and reads shapes and meshes |
| U3 | uses A-FILE-1 — opens, saves and recovers projects |
| U4 | uses A-PRM-1 — parameter list, autocomplete and uses |
| U5 | uses A-SOLV-1 — constraint, freedom and conflict views while sketching |
| U6 | uses A-PROF-1 — lists type, printer and machine profiles |
| U7 | uses A-LIB-1 — library search and insert |
| U8 | uses A-XCH-1 — runs imports and exports |
| U9 | uses A-DRW-1 — drawing sheets |
| U10 | uses A-PRT-1 — print preparation |
| U11 | uses A-WOOD-1 — cut list, layout and plans |
| U12 | uses A-ASM-1 — joints, interference and BOM |
| U13 | uses A-MOT-1 — links, drives and studies |
| U14 | uses A-CAM-1 — jobs and toolpaths |
| U15 | uses A-CAM-2 — simulation frames and warnings |
| U16 | uses A-CAM-3 — posting G-code |
| U17 | uses A-ELEC-1 — netlist, boards and wiring |
| U18 | uses A-ELEC-2 — automatic layout and routing |
| U19 | uses A-HELP-1 — hints, error coach and tutorial state |
| U20 | uses A-RPT-1 — builds and sends problem reports |
| P18 | provides: `hc_on_rebuild` and `hc_wait_rebuild` — wake the thread of a shell when a rebuild has news, and wait for a rebuild up to a given time, for callers without a window |
| P20 | provides: `hc_fetch_shape_mesh` — the mesh of a shape that a view named by its key, on any thread and without a context, for the pictures of the steps of a part |
| P21 | provides: `hc_request_preview`, `hc_take_preview` and `hc_cancel_preview` — ask for the ghost of what a command would make, computed beside the rebuild and announced by the event `preview_ready`, take it once with its mesh, and drop what waits; they change neither the document, its revision nor its undo list, and `HC_NOTHING_TO_DO` answers a command that makes no step with a shape |
| P22 | provides: `hc_execute_later` and `hc_request_rebuild` — run a command as `hc_execute` does but leave the rebuild it calls for waiting, until `hc_request_rebuild`, the next call that changes the document or `hc_wait_rebuild`, so that each move of a drag in an open sketch is drawn at once and the model is rebuilt when the pointer rests or the drag ends |
| P19 | provides: `hc_query_apart`, `hc_read_apart` and `hc_free_apart` — take what a slow view needs of the document as it is, read it on any thread with a way to stop it early (`HC_STOPPED`), and free it; the context goes on meanwhile |
| P23 | provides: `hc_load_printers`, `hc_printers_text`, `hc_free_printers` and `hc_save_printer` — read the printer profiles of the app, the space and the member, give them as JSON and free them; save the member's own changed copy of a printer; they belong to no context |
| P24 | provides: `hc_load_library`, `hc_library_text`, `hc_free_library`, `hc_search_library`, `hc_library_details` and `hc_library_mesh` — the parts of the library with the refused files named, the parts found by words on the shown shelves, the settings of a part at a size, and its triangles; they belong to no context |
| P25 | provides: `hc_load_cut_profiles`, `hc_cut_profiles_text` and `hc_free_cut_profiles` — read the cutting profiles of the app and the space as JSON and free them; they belong to no context |
| P26 | provides: `hc_take_cutting`, `hc_check_cutting`, `hc_close_cutting_gaps`, `hc_write_cutting` and `hc_free_cutting` — take the contours of a flat face or a sketch, check them with the operations and the kerf, close gaps with straight lines, write the DXF or SVG file, and free the contours; the model is not changed |
| P27 | provides: `hc_export_circuit` — write the project's circuit as a JSON file, all or none, `HC_NOTHING_TO_DO` when it has no parts |
| P28 | provides: `hc_load_stock`, `hc_stock_text`, `hc_free_stock` and `hc_change_stock_library` — read the lumber and sheet goods of the app, the space and the member as JSON and free them, and keep other sizes or a new stock in the library of the member or the space; they belong to no context |
| P29 | provides: `hc_take_process_export`, `hc_plan_process_export`, `hc_write_process_export` and `hc_free_process_export` — take the bodies that are made, grouped by process, and then on any thread without the context tell the groups with their files and what cannot be written, and write them into a folder per process, with a way to stop |
| P30 | provides: `hc_load_saw_profiles`, `hc_saw_profiles_text` and `hc_free_saw_profiles` — read the saw profiles of the app and the space as JSON, on any thread, and free them; they belong to no context |
| P31 | provides: `hc_read_library`, `hc_request_library`, `hc_change_space_library` and `hc_space_library_answer` — the space library with its requests and earlier versions, and changes to it; they belong to no context |
| P32 | provides: `hc_read_samples`, `hc_change_samples`, `hc_publish_sample`, `hc_sample_offer`, `hc_new_from_sample` and `hc_new_from_starter` — the sample projects and templates: list, approve, publish and open them |
| P33 | provides: `hc_messages` — the texts that answers carry by ID, with their values, as the source of the translations |
| P34 | provides: `hc_read_depths`, `hc_take_pixels`, `hc_open_depths`, `hc_get_depths`, `hc_grey_of_depths`, `hc_write_depths` and `hc_free_depths` — read a PNG or TIFF picture as a depth picture with progress and a way to stop, take the pixels of one that the shell unpacked, open one from its kept text, give its text, a report and a small grey picture, and write it as PNG with 16 bits; they belong to no context and may run on any thread, one at a time for one depth picture |
| K1 | Every function MUST have C linkage and use only C types; no C++ type, Qt type or kernel type crosses the interface |
| K2 | A C++ exception MUST NOT cross the interface; a failure is returned as a status code with a plain-language message |
| K3 | The interface MUST NOT expose B-rep shapes or kernel handles; shells receive only meshes, polylines and JSON |
| K4 | Every command, event and query MUST validate against the published schema, and the schema version MUST change when a message changes shape |
| K5 | `hc_execute` MUST NOT block on a geometry rebuild; the result is announced by an event. Only a command that names a face or an edge of a body waits for one, for at most 100 ms, and then returns `HC_BUSY` |
| K6 | All functions for one context MUST be called from one thread; the core does its own threading behind them |

---

#### A-DOC-1 — Document store and command log

Holds the open document and is the only place that changes it. A document stores intent, not geometry: the feature graph plus parameters is the source of truth, and shapes are a disposable cache (SRC-15#p46). Every user action is a serialisable command, so undo, redo, autosave and crash replay all work from one log (SRC-15#p45).

A command names its type and arguments, is checked, then applied as a whole or not at all. The log keeps each step with the document before and after it. Both share every part and feature that did not change, so undo is exact and unlimited across sketch and model work without copying the document. Commands that belong together (one drag, one dialog OK) carry the same `group` and form a single undo step.

Readers get an immutable snapshot of the document at a revision. That is what lets the evaluator work on another thread while the user keeps editing. The modules (woodworking, electronics, CAM and so on) register their own commands here, which is how every tool stays available in every project type (SRC-15#p45).

**As built.** The document is `src/core/document.*`. Each module of the core offers its commands as a table `commands()`: `project_commands.cpp` (parts, planes, names, type and units), `features/extrude_commands.cpp`, `attach/`, `sketch/` and `params/`; `src/core/modules.cpp` lists the modules, one line each, and the registry is joined from their tables, refusing a name two modules both use (#186). A command that reads the bodies says so in the same table, beside its function (#226; A-API-1). A new feature adds its own module and its line there, and no longer edits a central list of commands; a command that refuses leaves nothing behind, and a command can carry `remove` or `measure` to settle a clash of a sketch in the same step (R-SKT-024). Names of faces and edges are stored with each reference as the name and a fingerprint, and a repair command replaces or confirms them in one undo step (R-HIST-006). The commands of these modules read their arguments with one set of helpers, `src/core/sketch/args.h`, and the sketch commands that take formulas share one opening that works them out (#180). The view `history` (`src/core/history/views.cpp`) takes one snapshot and makes the plan of the model once for all its parts, not once for each (#372).

**Level.** component · **Realizes.** F-APP-1, F-APP-2, F-TYPE-1, F-HIST-1, F-FAB-1, F-SKT-10, F-SKT-11

| | Statement |
|---|---|
| P1 | provides: `execute(command)` — checks and applies one command atomically; returns the new revision or the reason it was refused |
| P2 | provides: `undo()` and `redo()` — step through the log, across sketch, model and settings changes; commands sent as one group are one step |
| P3 | provides: `snapshot()` — an immutable view of the document as it is now, for other components and threads |
| P4 | provides: command registry — modules register command types with a schema, a check and an apply function |
| P5 | provides: change events — which parts, features and parameters a command touched |
| P6 | provides: reference graph — which items use an item, and a refusal that names the loop when a link would create a cycle |
| P8 | provides: kept geometry — the shapes and meshes of imported bodies as texts under the hash of their content, saved with the project, each once however many steps use it |
| P7 | provides: `preview(command)` — what the document would be after a command, without a log entry or event |
| U1 | uses A-FILE-1 — appends each committed command to the journal; loads and saves the document |
| U2 | uses A-PRM-1 — checks expressions, names and parameter cycles before a command is accepted |
| K1 | Every change to the document MUST go through a registered command; no component edits the document directly |
| K2 | Undo followed by redo MUST restore a document whose saved JSON is byte-identical |
| K3 | The number of undo steps MUST NOT be limited while the document is open |
| K4 | A refused command MUST leave the document and the log unchanged |
| K5 | Item IDs MUST be unique within a document and MUST NOT be reused after a deletion |

---

#### A-EVAL-1 — Feature evaluator and cache

Turns the feature list into shapes. Each feature type is a pure function `evaluate(inputs, params) -> {shape, naming}`; the evaluator walks the graph from the first changed feature and reuses any result whose input hash it has seen (SRC-15#p44). Because the functions are pure, each feature is tested on its own with golden volumes, areas and face counts (SRC-15#p58).

There are two kinds of job. A preview job evaluates only the feature being edited against its cached parents and returns a coarse mesh, so a drag stays live. A commit triggers a full-quality rebuild. Both run on worker threads, and a newer job cancels an older one (SRC-15#p42, SRC-15#p45). A failure is caught on the feature that failed and reported there; the features before it keep their result (SRC-15#p57).

The built-in feature types live here: sketch-based solids, fillets, holes, patterns, fits, decoration, print features and casting states. Other modules register more types through the same interface. The cached result of every step also feeds the History bar pictures and the "final result while sketching" view.

**As built** (#27, #28). `src/core/eval` has the cache (`cache.*`, at most 512 MB), the hash of a step (`key.*`), the plan from a document to bodies and steps (`plan.*`), the registry of step types and the guard that turns an exception into a failure of that step (`steps.*`; each type states its version, its function, the settings of its feature that are lengths and where its step goes in the plan, so that the plan and the parameters read a new type from its one entry, #224), the evaluator (`evaluator.*`) and the thread with its jobs (`worker.*`). Two kinds of job exist. The rebuild runs from the first changed step. The preview (R-FEAT-008, `preview.*`, sped up in #247) is computed by a thread of its own, the `Previewer`: `request()` gives it a plan of one step with the bodies it uses and returns a number, an older request that waits or runs is dropped and what it makes is thrown away, and `take()` gives the ghost once. The ghost holds the coarse mesh (chord 0.5% of the body's diagonal, 20°), whether the mesh is the material a cut takes away, the check text, why the step cannot be built, how many steps were computed and the time taken; it is never stored in the cache as a result, and a step behind the rollback bar or without a shape gets no plan. The volume and box of the body before the step are kept from one preview to the next while the same body is being set, which is what makes a drag fast. The types registered are extrude, push_pull, revolve, sweep, loft, edge_profile, hole, socket, fit_piece, fillet, chamfer, shell, draft, split, lip, pattern, mirror, combine and the idler end (`steps.cpp`), their evaluation in `model_shapes`, `model_rounds`, `model_holes`, `model_patterns`, `model_mirrors`, `model_shells` (shell and draft, R-FEAT-013 to R-FEAT-015), `model_splits` and `model_lips` (split, pins, bosses, dovetails and lip, with `split_layout` for where they go, R-FEAT-021, R-FEAT-022), `model_fits` (socket and the test pieces of a fit, R-FEAT-023 to R-FEAT-025) and `model_edge_profiles` (R-FEAT-026). The plan passes over a feature whose condition is not met like a suppressed one, keeps its settings, and marks the steps that need its body as not built because it is off (R-PRM-012, `core::params::is_off`). The pictures of the History bar are drawn from the cached shapes through the view `step_shapes` (R-HIST-011). Steps of a document that take a reference of a part are the rounds, holes, patterns and mirrors as well as sketches (R-HIST-006). A step that fails keeps its settings and the last good shape of its body. A step may name, in `Step::after`, other steps of the plan whose body it needs as they left it, and the evaluator keeps the body that every step built (`after_`, which also gives a pattern the steps it repeats on its own body) and hands it over by step ID as `Inputs::left`, read with `model_steps::solid_of()` naming that step (#282); a sketch on a face uses this to find its face on the body as the last step before the sketch left it (R-SKT-006 C1, #276), and a step whose named step is not built yet is outdated, naming it. If the thread of the previewer cannot start, `request()` calls the listener, as the worker does, so that the shell shows the failure (#259).

**Level.** component · **Realizes.** F-HIST-1, F-HIST-2, F-HIST-3, F-HIST-4, F-HIST-5, F-FEAT-1, F-FEAT-2, F-FEAT-3, F-FEAT-4, F-FEAT-5, F-FEAT-6, F-FEAT-7, F-FEAT-8, F-FEAT-9, F-FEAT-11, F-FEAT-12, F-SKT-9, F-PRM-4, F-MACH-2, F-MACH-3, F-MACH-4, F-MACH-5

| | Statement |
|---|---|
| P1 | provides: `rebuild(snapshot)` — full-quality shapes, names and per-feature status, as a cancellable job |
| P2 | provides: `Previewer` (`eval/preview.h`) — a ghost of what one command would make: only its step is computed, against the shapes before it, as a coarse mesh that is never kept; one job at a time, always the newest; through the C interface as `hc_request_preview` and `hc_take_preview` |
| P3 | provides: feature-type registry — type name, parameter schema, and the pure `evaluate` function |
| P4 | provides: `result(feature, revision)` — the cached shape, mesh, input hash and status after any history step |
| P5 | provides: feature report — ok, warning or failed, with a reason in plain words and the references that were lost or guessed |
| U1 | uses A-DOC-1 — reads the document snapshot and registers feature commands |
| U2 | uses A-KERN-1 — every shape operation and tessellation |
| U3 | uses A-NAME-1 — names new faces and edges and resolves references |
| U4 | uses A-SOLV-1 — solved sketches as input to features |
| U5 | uses A-PRM-1 — parameter values and yes/no conditions |
| U6 | uses A-FILE-1 — optional shape cache stored in the project file |
| K1 | A feature function MUST NOT read or write anything except its inputs and parameters |
| K2 | The cache key MUST be a hash of the feature type, its version, its inputs and its parameter values |
| K3 | A newer job for the same document MUST cancel an older unfinished one, and a cancelled job MUST NOT publish results |
| K4 | A kernel error MUST be caught per feature and reported on that feature; it MUST NOT end the rebuild job or the app |
| K5 | Preview of a typical edit SHOULD finish in under 100 ms, and a full rebuild of a 50-feature part in under 1 s |
| K6 | A step that reads another body later in the plan MUST be built once the step of that body that it names is built, whether or not that body is finished |

---

#### A-KERN-1 — Kernel adapter

A thin layer around Open CASCADE (OCCT) 8, the only place in HackCAD that includes its headers. It offers the operations HackCAD needs in HackCAD's own terms: create, extrude, boolean, fillet, shell, draft, tessellate, hide lines, read and write STEP (SRC-17#p3).

The layer exists for two reasons. If a better kernel matures, it can replace OCCT here without changing features or shells. And every operation returns, with its result, the history of which input faces and edges became which output faces and edges, which persistent naming needs.

Kernel failures on fillets and booleans are a known high risk (SRC-15#p61), so each operation catches OCCT exceptions, checks that the result is valid, retries with a wider tolerance where that is safe, and otherwise returns a reason the user can act on, such as the largest fillet radius that still works.

Catching exceptions is not enough for stored shapes: the kernel's reader of its own text format trusts every count, reference and number, and a damaged text ends the process with an invalid memory access (#306). `shape_read.*`, `shape_words.*` and `shape_sound.*` therefore read that format themselves: counts are bounded by the text that is left, a shape refers only to earlier shapes, nesting and numbers have limits, and edges, corners and faces must fit together before any other operation sees the shape. A second process for each shape was weighed and rejected, because the app would still have to read what that process sends back, and every rebuild would wait for it.

Open CASCADE also keeps some values that all threads share, without a lock (#419). What it makes on its first use is made once, before the first operation in the process, in the one function that every operation passes; the part of the hidden-line projection that writes such values each time runs for one view at a time. The implementation site lists the others that were found, and why they are left.

**Level.** component · **Realizes.** F-FEAT-1, F-FEAT-3, F-FEAT-4, F-FEAT-5, F-FEAT-7, F-FEAT-9, F-XCH-3, F-DRW-1

| | Statement |
|---|---|
| P1 | provides: solids — make, extrude, revolve, sweep, loft, boolean, fillet, chamfer, shell, draft, split, thread, and a carving: a smooth surface over a grid of at most 400 × 400 heights, closed to a body, flat or round a cylinder or a cone |
| P2 | provides: measure — volume and area (of a body with a surface of more than 100 spans by the kernel's plain method, as its adaptive one takes most of a minute), bounding box, centre of mass, distance, interference volume, face and edge counts |
| P3 | provides: `tessellate(shape, chord, angle)` — triangles per face and polylines per edge |
| P4 | provides: hidden-line projection of a shape on a plane, as visible and hidden 2D curves |
| P5 | provides: STEP read (AP203, AP214 and AP242) and write (AP242 and AP214), and binary shape storage for the cache |
| P6 | provides: operation history — for every operation, which input faces and edges were modified, generated or deleted |
| K1 | OCCT headers and types MUST NOT appear outside this element |
| K2 | Every operation MUST return a result or an error value; no kernel exception leaves the adapter |
| K3 | A result that fails the kernel's validity check MUST be returned as an error, not as a shape |
| K4 | OCCT MUST be linked dynamically on the desktop, and HackCAD MUST NOT use its viewer: it includes and links no viewer module itself, and loads no drawing backend; `TKService`, `TKV3d` and `TKVCAF` are loaded only because the kernel's STEP module links them |
| K5 | Operations MUST be safe to call from several worker threads on separate shapes, also as the first use of the kernel in the process, and MUST give each thread the result it would get alone |
| K6 | A shape kept as text MUST be read by HackCAD's own checked reader, never by the kernel's, and a text that is not a consistent shape MUST be returned as an error, whatever it holds |

---

#### A-NAME-1 — Persistent naming

Gives faces and edges names that survive a rebuild, so a fillet still finds its edge after an earlier dimension changes. A name is the path that made the face or edge: feature ID, sketch entity ID and role, such as `extrude-7/line-3/side` (SRC-15#p45).

References in the document store these names. After a rebuild the resolver first looks for the same name. If it is gone or ambiguous, the resolver looks for the closest match by geometry and marks the reference as a guess, so the user is told; if nothing is close enough, the reference is reported lost and the repair screen lets the user pick again. This is the biggest technical risk in the project (SRC-15#p60-61), so it is tested on a growing set of saved models: every tutorial step is stored, an upstream value is changed, and all references must still resolve (SRC-29#p7).

Names are built from the operation history the kernel adapter returns. OCCT's own naming framework is not used, because HackCAD's names must also work without a kernel-specific document.

**As built** (#28). `src/core/naming` has the scheme of names and its versions (`scheme.*`), the names of faces, edges and corners (`names.*`), the reference with its fingerprint and the three answers found, likely and lost (`reference.*`), what a file stores (`stored.*`) and the words of the cards (`words.*`). A likely match is flagged and changes nothing until a member accepts it; two parts about equally alike are lost. The score is 0.40 neighbours, 0.25 direction, 0.25 position and 0.10 size; likely needs at least 0.80 and 0.10 above the second. On the corpus of 51 models and 249 edits 1,051 references were right, 1 marked and 2 lost, and none was wrong; the corpus has to grow to 200 models and the tutorials for 1.0.

**Level.** component · **Realizes.** F-HIST-2, F-SKT-1, F-SKT-6

| | Statement |
|---|---|
| P1 | provides: `name(operation history, feature)` — a generator-path name for every new or changed face and edge |
| P2 | provides: `resolve(reference, shape)` — exact, guessed with a similarity score, or lost |
| P3 | provides: named features of a part — slots, holes and faces listed by the name a user sees |
| U1 | uses A-KERN-1 — operation history and geometric measures for the similarity fallback |
| K1 | The same inputs and parameters MUST always give the same names, on every platform |
| K2 | A reference resolved by similarity MUST be flagged as a guess; it MUST NOT be reported as exact |
| K3 | A reference MUST NOT be silently dropped; an unresolved one is reported lost with the feature that needs it |
| K4 | On the naming corpus at least 95% of parametric edits MUST rebuild with every reference resolved |

---

#### A-SOLV-1 — Sketch solver

Solves sketches: given lines, arcs and circles plus constraints and dimensions, it finds positions that satisfy all of them, and says what is still free. It wraps PlaneGCS, the solver from FreeCAD (SRC-15#p43, SRC-17#p3), and adds what HackCAD needs to explain itself: each remaining freedom as a direction, and each clash as the smallest useful set of rules that disagree.

The parts of an assembly are not placed by it: the positioning constraints need the joints and links of the assembly at the same time, so A-ASM-1 solves them (#105).

The component is stateless: a sketch and a drag target go in, positions and a report come out. Property tests throw random drags at it and check that constraints still hold and that the count of freedoms is right (SRC-15#p58). The repeatability limit of 1e-6 mm is assumed. PlaneGCS is LGPL, so it is built as its own shared library from a pinned FreeCAD release. Its upstream source also uses Boost.Graph headers and FreeCAD's console and configuration headers; HackCAD supplies small stand-ins for these, so the only extra dependency is Eigen.

Solving a whole sketch and finding what is free or in conflict are PlaneGCS's own. A drag step is not: PlaneGCS with a temporary drag rule solves densely and is too slow for a frame. A drag first meets the rules with the point pinned where the pointer is, using a sparse least-change Newton step over PlaneGCS's own rule errors and gradients; where the pointer is out of reach, it moves the point as near to the pointer as the rules allow, by steps along the rules followed by the same Newton step back onto them; only where both fail does it fall back to PlaneGCS with a temporary drag rule.

**As built.** The solver is in `src/core/sketch`: `solver.cpp` (solve, free directions, drag), `gcs_model.h` and `gcs_model.cpp` (a sketch as PlaneGCS works on it: solving, dragging and the checks of a result), `gcs_rules.*` (what each constraint type becomes, in one place: a type has an enumerator, a name and a `case`, and a type left out does not compile) `freedom.cpp` and `missing.cpp` (what is free of each shape, and what is still missing); these are the only files that know PlaneGCS and Eigen. The same folder holds what a sketch needs besides solving: drawing of shapes, suggestions while drawing, the editing commands (fillet, offset, trim, mirror, spline points), regions and the saved form. `clash.cpp` explains a new or changed rule that cannot hold: it halves the rules until the fewest that still clash are left (QuickXplain), names them in one sentence, and solves each way out before it is offered; a large sketch is judged first by what lies near the rule and by the rules that its sparse equations blame, with `solve_patiently()` for far starts. `lock_position.cpp`, `fits.cpp`, `dimensions.cpp`, `measure.cpp`, `sizes.cpp` and `standing.cpp` give Lock position, the rules that fit a selection, the dimension that a pick gives and what it measures, formulas for sizes, and what a sketch still needs. The search remembers nothing from an earlier one, so a card is the same in any order. Over 440 wishes on 11 sketches the clashes take 0.17 s on average and one, the frame of 544 rules, takes 4.7 s, so K5 is met on average only.

**Level.** component · **Realizes.** F-SKT-1, F-SKT-2, F-SKT-3, F-SKT-4, F-SKT-5, F-SKT-6, F-SKT-7, F-SKT-8

| | Statement |
|---|---|
| P1 | provides: `solve(sketch)` and a `Drag` that is stepped to the pointer — new positions, or the reason there is no solution |
| P2 | provides: degrees of freedom — the count, each free direction with the geometry it moves, how each shape can move as a whole, and the sizes and places that are still missing |
| P3 | provides: conflict report — the constraints that disagree, the redundant ones, and for a new or changed constraint the fixes that would resolve it, each with the geometry it leads to |
| P4 | provides: refusal of a constraint that does not fit its entities, and auto-constraint suggestions while drawing |
| P6 | provides: the sketch editing that needs the solver — fillet, offset, trim and extend, mirror, patterns and splines |
| P7 | provides: lock position — the rules that hold the shapes of a selection where they are, adding only what is missing, and the dimension that a pick gives, with the size that a reference dimension measures |
| K1 | A drag step of a sketch with 200 entities SHOULD finish in under 16 ms at the 95th percentile |
| K2 | When no solution exists the solver MUST return the original positions unchanged |
| K3 | The same sketch and drag MUST give the same result within 1e-6 mm |
| K4 | PlaneGCS MUST be built as a separate shared library on the desktop, and its types MUST NOT leave this element |
| K5 | The conflict report of a new rule SHOULD be complete within 3 s, and within 0.2 s on average, for the sketches of 200 shapes of the test corpus; it MUST name the same rules and the same ways whatever was asked before |

---

#### A-PRM-1 — Parameter engine

Evaluates named values and formulas. A formula can use other parameters and mix units, such as `travel + 100` or `3 in + 5 mm`; parameters are evaluated in dependency order and a cycle is refused with the loop named (SRC-15#p39, SRC-15#p46).

Names are looked up in scopes. A name used in a part is found in that part first, then in the project. `printer.slip`, `stock.thickness` and `gear.teeth` name the printer, material and template scopes, which are read-only here and come from a profile, the stock a part was cut from, or a library part (SRC-15#p39, SRC-18#p5). Variant tables are sets of parameter values, so a variant is only another way to fill in the same parameters.

The engine is a pure function from a parameter table to values, with no knowledge of features. The document store asks it to check an expression before a command is accepted; the evaluator asks it for values.

**Tolerances and fits.** `src/core/tolerance` works out what a tolerance allows and looks up fits in `data/fits/iso-286.json` (#85). The table is read-only data that names its source; codes and sizes outside it are refused, never estimated.

**Level.** component · **Realizes.** F-PRM-1, F-PRM-2, F-PRM-3, F-PRM-4

| | Statement |
|---|---|
| P1 | provides: `parse(expression)` — a checked formula with its units, or the position and reason of the error |
| P2 | provides: `evaluate(parameters, scopes, variant)` — every value in millimetres, degrees, count or yes/no |
| P3 | provides: dependency order, uses of a name, and the loop when a cycle is found |
| P4 | provides: autocomplete list with current values |
| P5 | provides: the table of variants, and sets of parameters written and read as text |
| P6 | provides: the smallest and largest size that a tolerance allows, and the built-in table of ISO 286 fits with its source |
| U1 | uses A-PROF-1 — read-only printer and machine values |
| K1 | A cycle MUST be refused with the names in the loop, and the previous values MUST stay in force |
| K2 | Values in the printer, material and template scopes MUST NOT be changed by a document command that edits parameters |
| K3 | A formula that adds a length to an angle, or divides by zero, MUST be refused with a reason |
| K4 | Evaluation MUST NOT run any code other than the built-in arithmetic and functions |

---

#### A-FILE-1 — Project file format

Reads and writes `.hackcad` files and the recovery journal. A `.hackcad` file is a zip with versioned JSON: `manifest.json` (format version, app version, units, thumbnail), `document.json` (parameters, parts, features, sketches, assemblies, drawings), `library/` (copies of the library templates used, so the project opens offline), an optional `cache/` of shapes, and `thumb.png` (SRC-15#p48).

The JSON is written with a stable key order and one feature per array entry, so designs diff well in git. Fields this version does not know are kept and written back, so a newer file survives an older app. Every format change ships one pure function, `migrate_vN_to_vN+1`, and opening an old file runs the chain (SRC-15#p48).

The journal is a separate file that receives each committed command as it happens. After a crash the app reopens the last saved or autosaved project and replays the journal; autosave runs every 60 seconds (SRC-15#p57). The same JSON reader serves profiles and library templates.

The sources name no JSON or zip library. Assumed: a small JSON reader and writer in the core, since stable order and unknown fields need one anyway, and zlib (already pulled in by lib3mf) for the zip.

**As built** (#28). The format of this HackCAD is version 2: version 1 added the project type and told inch fractions from decimal inches; version 2 adds `naming`, the version of the rules by which parts are named, to the manifest, and a `seen` fingerprint beside each stored reference. A change of the rules for names needs a step of its own in `src/core/naming/scheme.*` and one in the format. A file of a newer HackCAD opens only after the member agrees, and keeps what it has that is new.

**Level.** component · **Realizes.** F-APP-1, F-APP-2

| | Statement |
|---|---|
| P1 | provides: `read(path)` and `write(path, document)` — a whole project, with problems listed by field |
| P2 | provides: `migrate(json)` — the chain of version steps up to the current format |
| P3 | provides: journal — append a command, list the commands since a save, and clear |
| P4 | provides: shape cache — store and fetch a shape by its input hash; not built, it comes with A-EVAL-1 |
| P5 | provides: JSON reader and writer with stable key order and unknown fields kept |
| P6 | provides: the version of the rules for names (`naming` in the manifest) and the step that turns the stored names of an older rule into those of this one, for the document and for each line of the journal |
| K1 | Saving MUST write a temporary file and then replace the target, so a crash never leaves a half-written project |
| K2 | Saving an unchanged document twice MUST give byte-identical JSON |
| K3 | Unknown fields MUST be preserved on save at every level of the document |
| K4 | A file with a newer format version MUST open only after the member confirms, and MUST keep its format version and everything unknown when it is saved |
| K5 | Deleting the shape cache from a file MUST NOT change the model it opens as |
| K6 | Reading a damaged or hostile file MUST end in an error message, never in a crash or a write outside the project |
| K7 | An older file MUST open with every reference whole: a file of format version 1 gains the rules of version 2 on opening, and its stored names are upgraded step by step |

---

#### A-PROF-1 — Type, printer and machine profiles

Loads everything a space can configure as data. A type profile sets the start templates, toolbar layout, units, library shelves, drawing template and export presets of a project type; there are four: Woodworking, 3D print, Electronics and Machining (SRC-15#p4-6, SRC-15#p45). A printer profile holds build volume, colour slots and clearance values. A machine profile holds travel, maximum feed and spindle speed, the tool-change method, probe and bitsetter support, and the G-code post (SRC-15#p55). The tool library lists the bits the space owns.

Profiles ship with the app. A space can override them from a shared folder, and a user from their own folder; the nearest one wins field by field. Version 1 ships the Prusa MK4, the Bambu P1S with AMS and the Shapeoko 3 XL. The space adds its other machines with the setup wizard; the Genmitsu waits until its controller is written (SRC-32).

A saw profile holds the kerf and whether parts keep their grain direction. A space's profile takes the place of the shipped one with the same ID as a whole, not field by field (#75). The same holds for a machine: a measured profile never keeps a value of the shipped one unseen (#90).

Cutting profiles, saws and printers are kept by their ID, and one loader puts their files into the list, layer by layer: a faulty file and a second file of a layer with the same ID are left out and reported with the reason, and an entry of a later layer takes the place of the one with its ID. The built-in files go through the same loader, where a fault is a fault of the build (#373).

Adding a project type or a machine is therefore a data file, not code.

**Level.** component · **Realizes.** F-TYPE-1, F-TYPE-2, F-TYPE-3, F-PRT-1, F-CAM-3, F-CAM-6, F-MACH-2

| | Statement |
|---|---|
| P1 | provides: type profiles — templates, toolbar groups, tool sets, units, shelves, drawing template and export presets |
| P2 | provides: printer profiles — build volume, slots, nozzle and clearance values |
| P3 | provides: machine profiles and tool library — travel, feeds, spindle, tool change, probe, post the bits the space owns and a starter set from the data of the makers |
| P4 | provides: layered lookup — built-in, then space folder, then user folder, with the source of each value |
| P5 | provides: standard tables shipped as data — ISO 286 fits, thread sizes and material shrink values, each with its source |
| P6 | provides: saw profiles — the kerf and whether parts keep their grain direction on the sheet, built in and changed by a space |
| U1 | uses A-FILE-1 — reads versioned JSON and keeps unknown fields |
| K1 | A profile MUST hold data only; nothing in it is executed |
| K2 | A missing or invalid override file MUST be reported and skipped, and the built-in profile used |
| K3 | A machine profile without measured travel MUST be marked as not ready to post |
| K4 | Built-in profiles MUST be read-only; a change is saved to the space or user folder |

---

#### A-LIB-1 — Component library

Gives every project the same parts: fasteners, motors, bearings, boards, lumber, sheet goods and metal stock. A library item is itself a parametric HackCAD part with a size table, named connectors for snapping, a footprint (what it cuts into a host) and metadata such as its dimension source, so one mechanism serves built-in parts, gears and members' own templates (SRC-15#p48, SRC-15#p50-51).

There are three shelves of origin: the built-in library, read-only and updated with releases; the space library on a shared drive, curated by an admin; and the user's own. Inserting a part copies a snapshot of the template into the project, so the project opens without a network.

A part is inserted as a Reference (a ghost, left out of the bill of materials and exports), a Part (a real body) or a Footprint (a real part that also cuts the host). Connectors found under the pointer drive the snap and the proposed joint.

The same component reads and writes the space folder and turns a part into a shape for a sketch, so the window holds no rule about either.

A text that is about to be saved, sent or published is read in one place, `space_files::sendable_part()` (`space_files.h`, #357): it reads the part and then refuses what may not be put in a library, so that what may be sent is stated once.

**Electronic parts.** A library file may have the member `electronic` (`src/core/library/electronic.h`, #116): what a circuit board needs to know of the part. The project keeps the same file, so pads and bodies stay as they were when the library changes. The word footprint means two things here: what a part cuts into its host, and the pads of an electronic part. The code calls the second pads.

**Stock.** Lumber, sheet goods and metal are entries of data, not parametric parts (`src/core/stock/library.h`, #73, #84): a table in `data/stock`, then the files in `stock` of the space folder and of the member's own, each replacing only what it names. The space folder is read on a thread of its own for at most two seconds, with a local copy to fall back on.

**Level.** component · **Realizes.** F-LIB-1, F-LIB-2, F-LIB-3, F-WOOD-1, F-MACH-1, F-ELEC-9

| | Statement |
|---|---|
| P1 | provides: search and shelves — items by name, size, tag and standard, in the order of the shelves shown, through `hc_search_library` |
| P2 | provides: `insert(template, size, mode, target)` — a command that adds a snapshot and an instance |
| P3 | provides: connectors — named frames for snapping and joint suggestions, and `hc_library_details` with sizes, settings and source |
| P7 | provides: `hc_load_library` — the built-in parts, then those of the space's and the member's library folders, with the refused files named |
| P8 | provides: `hc_library_mesh` — a part at one of its sizes as triangles, for its picture |
| P9 | provides: the space library — the shared parts read in the background with a local copy, requests and approval, earlier versions, suggestions and samples |
| P10 | provides: shapes — the outline of a part seen from the top, the front or the side, with its rules, for a sketch |
| P11 | provides: `hc_measured_plate` — what is known of a plate that a member measures: the measure that comes next, what cannot be, its holes, and the finished part for My library |
| P12 | provides: electronic parts — pins, pads, silkscreen, holes, height and ports for a circuit board |
| P4 | provides: footprints — the cut a part makes in its host |
| P5 | provides: publish — turn a part into a template with chosen parameters exposed and the rest locked |
| P6 | provides: stock items — lumber, sheet goods and metal in its shapes and alloys, with nominal and actual sizes, built in, of the space and of the member, through `hc_load_stock` and `hc_change_stock_library` |
| U1 | uses A-DOC-1 — inserts through commands |
| U2 | uses A-EVAL-1 — builds a template at a chosen size and applies footprints |
| U3 | uses A-FILE-1 — reads template files and stores snapshots in the project |
| U4 | uses A-PROF-1 — shelves per project type and the space library folder |
| U5 | uses A-KERN-1 — the outline and edges of a built part seen from a side |
| K1 | A template MUST hold data only; a file that contains anything executable is refused |
| K2 | The project MUST open with all its library parts when the library folder cannot be reached |
| K3 | The built-in library MUST be read-only |
| K4 | Every built-in item MUST name the source of its dimensions |

---

#### A-XCH-1 — Importers and exporters

Reads and writes every file format except HackCAD's own. Each exporter is a pure function `export(shapes or sheet, options) -> bytes`, so each format is tested without the user interface by parsing what it wrote (SRC-15#p51).

It writes STL, 3MF with colours and plates (through lib3mf), STEP, DXF (R12 and 2000), SVG, PDF and CSV; it reads STEP, meshes (STL, OBJ, 3MF) as reference bodies, and SVG and DXF as sketch geometry. HackCAD has its own DXF and SVG writers so that arcs stay arcs, sizes are true, and layers and colours follow the operation. A PDF is written by Qt's PDF writer in the shell, from the same drawing code as the sheet on the screen: it embeds the fonts and keeps lines as lines. HackCAD then takes out the time of writing, so that the same sheets give the same bytes on a computer with the same fonts, and adds the wish to print at actual size, which Qt cannot. The 0.01 mm limit on scale is assumed.

Two checks run before any 2D file is written, because they cause most real failures: segments are joined within 0.001 mm, and open loops are reported (SRC-15#p52).

**Level.** component · **Realizes.** F-XCH-1, F-XCH-2, F-XCH-3, F-XCH-4, F-FEAT-11

| | Statement |
|---|---|
| P1 | provides: mesh export — STL and 3MF from tessellated bodies with colours, slots and plates |
| P2 | provides: solid exchange — STEP in and out |
| P3 | provides: flat export — DXF, SVG and PDF from faces, sketches, sheets and layers |
| P4 | provides: table export — CSV from named columns and rows |
| P5 | provides: import — STEP as parts or references, and STL, OBJ and 3MF meshes as reference bodies, as the arguments of one command with the geometry in it; SVG and DXF as curves with their layers; PNG and TIFF pictures as depth pictures with up to 16 bits, read by HackCAD's own readers with the size checked first, and depth pictures out as PNG with 16 bits |
| P6 | provides: pre-export check — open loops, unit and size problems |
| P7 | provides: export by process — the bodies that are made, grouped by how they are made; each group has a maker for its files, and one without a maker is listed and not written |
| U1 | uses A-KERN-1 — tessellation, STEP and face outlines |
| U2 | uses A-DRW-1 — sheets as flat graphics |
| U3 | uses A-PRT-1 — plates, placement and filament slots for 3MF |
| K1 | An exporter MUST NOT change the document, read the clock or write to disk; it returns bytes, and a writer that knows no format puts the files of one export on the disk, all or none |
| K2 | The same input and options MUST give the same bytes |
| K3 | Flat exports MUST be at true scale: DXF sets `$INSUNITS`, SVG sets width and height in mm, and a 100 mm line measures 100 mm within 0.01 mm |
| K4 | Circles and arcs MUST be written to DXF and SVG as true arcs, not as line segments |
| K5 | A contour that is open by more than 0.001 mm MUST be reported before the file is written |
| K6 | A file to import is untrusted: a shell MUST read it in a process of its own, so that a file that breaks the kernel's reader ends that process and not the app |

---

#### A-DRW-1 — Drawing engine

Turns a model into paper. It places projected, section and detail views of a part on a sheet, works out hidden lines through the kernel, lays out dimensions by drafting rules, and fills the title block, hole tables and thread callouts from the model (SRC-15#p11, SRC-15#p18).

The result is a flat list of lines, arcs, text and fills in millimetres, which the viewport draws and the exporters write; the two can therefore never differ. The same dimension layout (extension lines, stacked tiers, equal features dimensioned once) is used for sketches in the viewport and for sheets (SRC-15#p41). Sheets and exports always use the Standard style, whatever the user has chosen on screen.

Sheets hold no copies of geometry. When the model changes, views are recomputed; hidden-line results are cached per view (SRC-15#p52). The 0.01 mm limit on paper is assumed.

**Level.** component · **Realizes.** F-DRW-1, F-DRW-2, F-DRW-3, F-DRW-4, F-MACH-3, F-WOOD-5, F-WOOD-7

| | Statement |
|---|---|
| P1 | provides: `layout(sheet, snapshot)` — flat graphics for one sheet, with any dimension whose reference was lost |
| P2 | provides: projected, section, detail and isometric views, in first or third angle |
| P3 | provides: dimension layout rules, in Guided and Standard label styles |
| P4 | provides: hole table, thread callouts, datum labels, tolerance block and title block from model data |
| P5 | provides: 1:1 templates — true-size outlines tiled over pages with a check square |
| P6 | provides: marks on faces — the commands `mark_machined`, `unmark_machined`, `set_datum` and `remove_datum` and the view `machined_faces`, and the finish symbols, datum letters and geometric tolerance frames of a sheet |
| U1 | uses A-KERN-1 — hidden lines and section cuts |
| U2 | uses A-EVAL-1 — shapes, hole features and model dimensions |
| U3 | uses A-DOC-1 — sheet commands and document properties |
| K1 | Sheets and exports MUST always use the Standard dimension style |
| K2 | A view MUST update after a model change; a dimension whose edge is gone MUST be marked, not deleted |
| K3 | View geometry MUST be at the sheet's scale within 0.01 mm on paper |

---

#### A-PRT-1 — Print preparation

Gets bodies ready for a printer. It checks each body against the printer's build volume, compares orientations by support need and surface finish, flags areas that need support, and packs copies on plates grouped by material (SRC-15#p19, SRC-15#p28).

Slicing stays in the member's own slicer. HackCAD's job ends with a 3MF that opens there with the right colours in the right filament slots and the plates already arranged. Printer limits come from the printer profile; nothing here is fixed in code.

**Level.** component · **Realizes.** F-PRT-1, F-PRT-2, F-PRT-3, F-XCH-2

| | Statement |
|---|---|
| P1 | provides: bed check — which bodies do not fit, in which direction and by how much |
| P2 | provides: orientation candidates — each with support area, height and a finish rating |
| P3 | provides: support check — faces steeper than the printer's overhang limit |
| P4 | provides: plate packing — quantity, spacing and grouping by material |
| P5 | provides: slot map — colour and filament slot for every body and face |
| U1 | uses A-KERN-1 — bounding boxes and tessellation |
| U2 | uses A-EVAL-1 — the bodies to print |
| U3 | uses A-PROF-1 — build volume, slots and limits of the printer |
| K1 | A body larger than the build volume MUST be flagged and MUST NOT be placed on a plate |
| K2 | Packed bodies MUST stay inside the build volume and MUST NOT overlap |
| K3 | Packing the same bodies with the same settings MUST give the same plates |

---

#### A-WOOD-1 — Woodworking

The woodworking module. It registers the features a woodworker needs (cut from stock, dado, rabbet, mortise and tenon, dowel, pocket hole, box joint, cabinet, drawers, glue-up, turning profile, inlay) and derives what the shop needs from them: cut list, board feet, sheet count, sheet layout and lumber order (SRC-15#p6, SRC-15#p19).

Each part remembers the stock it was cut from, its grain direction and its cuts, so the cut list is always computed from the model and never stored (SRC-15#p47). Joinery changes both parts of a joint in one step, and a lengthened part shows why in the cut list.

Printed plans are built here from drawing sheets: an overview, one page per part with fractional dimensions, the cut list and optional 1:1 templates.

The code is in the core modules `stock`, `joints`, `cabinets`, `assembly` and `plans`, with the saw profiles in `saws` (A-PROF-1). Cabinets use the joints of the module `joints` and drawer slides from the library. The cut list, the order and the layout are in `stock`, the pages of the plans in `plans`; they are views that stand apart: they work on a snapshot in the background and can be stopped. The shell puts the pages of the core on paper and into the PDF.

**Level.** component · **Realizes.** F-WOOD-1, F-WOOD-2, F-WOOD-3, F-WOOD-4, F-WOOD-5, F-WOOD-6, F-WOOD-7, F-WOOD-8

| | Statement |
|---|---|
| P1 | provides: woodworking feature types as history steps — cut from stock (`stock_cut`), panel from boards (`glue_up`), joint (`joint`), cabinet (`cabinet`, `panel`), drawers (`drawers`, `slides`), turned part (`turning`) and inlay (`inlay`) |
| P2 | provides: cut list — the view `cut_list` with part, quantity, stock, finished or rough size, grain and notes such as added tenon length, and `cut_list_csv` with the same as text |
| P3 | provides: sheet layout — the view `sheet_layout` with parts placed on sheets with kerf and grain respected |
| P4 | provides: lumber order — the view `lumber_order` with board feet, pieces, lengths or sheets for each stock, and the command `set_cut_list` for the waste factor, the kerf and the grain |
| P5 | provides: plan set — the view `plan_set` with the sheets, their pages in order and the templates, and the command `set_plan_set` for the paper, the order and what is left out |
| P6 | provides: stocks of a project — the commands `use_stock`, `change_stock`, `add_stock_cut` and `edit_stock_cut`, for a length of metal `add_stock_bar` and `edit_stock_bar` (the step `stock_bar`), and the views `stock` and `stock_cuts`; the project keeps a copy of each stock |
| P7 | provides: panels from boards — `add_glue_up`, `edit_glue_up` and the views `glue_ups` and `glue_up_preview` |
| P8 | provides: joints — `add_joint`, `edit_joint`, the views `joints` and `joint_preview`, and the parts that got longer |
| P9 | provides: cabinets and drawers — `add_cabinet`, `edit_cabinet`, `add_drawers`, `edit_drawers`, `edit_panel`, the view `cabinets` and `cabinet_preview` |
| P10 | provides: test fit and build order — the views `test_fit` and `build_order` and the commands `fix_fit` and `set_build_order` |
| U1 | uses A-EVAL-1 — registers and evaluates woodworking features |
| U2 | uses A-DOC-1 — registers woodworking commands |
| U3 | uses A-LIB-1 — lumber and sheet stock with actual sizes |
| U4 | uses A-PROF-1 — saw kerf and grain defaults |
| U5 | uses A-ASM-1 — quantities of placed parts |
| U6 | uses A-DRW-1 — plan pages and 1:1 templates |
| U7 | uses A-KERN-1 — overlaps, distances and the shapes of parts before and after a joint |
| K1 | The cut list MUST be computed from the model on demand and MUST NOT be stored in the document |
| K2 | Sizes MUST come from the stock's actual dimensions, not its nominal ones |
| K3 | A layout MUST keep the saw kerf between parts and MUST NOT turn a part against its grain |

---

#### A-ASM-1 — Assembly and joint solver

Puts parts together. An instance is only a reference to a part, library item, board or sub-assembly, plus a transform, so a 500-part assembly stays light (SRC-15#p45). Joints (fastened, revolute, slider, cylindrical, planar, ball) are solved by a small rigid-body solver that finds where every instance sits and how it can still move.

Flat placement, such as a button that must line up with a case opening, is solved by the same solver at the same time. SRC-15#p46 proposed the sketch solver with each part as a rigid body; but that one works in one plane and knows no joints, so a part could not have both, and neither solver could name a contradiction between them. The result is a transform and a state in plain words: Placed, Partly placed or Free.

The component also answers questions about the whole: what overlaps, what order it explodes in, and what to buy, print and cut, grouped by fabrication process. The 16 ms target for a dragged joint is assumed from the sketch budget; the sources ask only that 500 parts stay interactive (SRC-15#p21).

**As built.** `src/core/assembly` has the instances and the sub-assemblies: `instance.h` for what the project keeps, `instances.h` for the ways to a part through the sub-assemblies, `instance_commands.cpp` for the commands and `instance_views.cpp` for the view `assembly`. The project keeps two flat lists, `instances` and `assemblies`. The bodies of a part are made once; placing it adds a turn and a shift for the view and for a STEP file, which writes each part once and names it at every place. Interference is in `interference.cpp`, the exploded view and the bill of materials are listed on the pages of the implementation site.

The solver of the joints is `solver.cpp` with `solver_system.cpp` and `solver_pose.h`; it knows only bodies, frames and numbers. The bodies form a tree from the one that stays still, and a body of the tree has only the free movements of its joint, so such a joint is held exactly. A joint that closes a loop gives equations between these movements. They are solved by steps of least change from where the parts stand, in small turns, with the sparse factorisation of Eigen that the sketch solver uses too. The other constraint library of the project, PlaneGCS, works in a plane and cannot hold bodies in space. Each sub-assembly is solved on its own and is one rigid body where it is placed, so its joints cannot be moved from outside. `mate.h` has what the project keeps of a joint, `mates.h` the joints at work after every command, `mate_frames.h` what a pick is good for, `touching.h` the parts that touch, and `offers.h` the suggestions. On an Apple M5 Pro a chain of 499 hinges pulled at its end takes 3.5 ms.

Positioning constraints are called placings in the code, since "constraint" and "rule" are taken by the sketches. `placing.h` has what the project keeps of one, `placing_ends.h` the picked face, edge, opening or whole part and its place after a change, `placing_rules.h` what the solver gets and the sentences that people read, `placing_commands.h` and `placing_views.h` the commands and the view, and `placing_states.h` the states. To the solver each one is a rule: a few equations between places and turns of bodies (`solver_rules.cpp`). A part that no joint leads to gets a link of its own that lets it shift twice and turn once in the plane of its constraint. `solver_free.cpp` finds the free directions from the same equations. On an Apple M5 Pro one step of dragging takes about 5 ms with 50 parts and 100 constraints.

**Level.** component · **Realizes.** F-ASM-1, F-ASM-2, F-ASM-3, F-ASM-4, F-WOOD-8, F-SKT-11

| | Statement |
|---|---|
| P1 | provides: instances and sub-assemblies — insert, move, group, and edit the source part in place |
| P2 | provides: `solver::solve(problem)`, `pull` and `drive` — a transform for every instance and the values of every joint, or a set of joints that disagree; `free_movements` counts the free movements of every instance, and `free_ways` finds their directions |
| P3 | provides: joint suggestions from the connectors of a library part, and fixed joints for parts that touch |
| P4 | provides: part positioning constraints between parts and to a face, edge or opening, solved together with the joints, and the state of each part — Placed, Partly placed with its free directions, or Free — in the view `placements` |
| P5 | provides: interference check — pairs that overlap, with the volume, and pairs closer than a given gap |
| P6 | provides: exploded order and bill of materials grouped by process |
| U1 | uses A-DOC-1 — assembly commands and the reference graph |
| U2 | uses A-EVAL-1 — shapes of the parts |
| U3 | uses A-KERN-1 — interference and distance |
| U4 | uses A-SOLV-1 — only the look and the words of the conflict card; it solves nothing for the assembly |
| U5 | uses A-LIB-1 — connectors and footprints of library parts |
| K1 | An instance MUST NOT copy the geometry of its source |
| K2 | Reference bodies MUST be left out of the bill of materials and exports |
| K3 | A joint that cannot be satisfied MUST be reported, and every instance MUST keep its last valid place |
| K4 | An assembly of 500 instances MUST stay interactive: solving one dragged joint SHOULD take under 16 ms |

---

#### A-MOT-1 — Motion links and studies

Makes assemblies move. A link ties two joints together by a ratio (gear, belt, lead screw, rack), a drive turns one joint, and a study runs the mechanism through a cycle while recording any joint value and checking for collisions (SRC-15#p17, SRC-15#p22).

It also holds the calculations that go with a mechanism: belt length from pulley sizes and centres, gear centres from module and teeth, steps per millimetre and per degree from motor and microstepping, the type and swing of a four-bar linkage, and the lifted weight against a spring's range. These are plain functions with exact expected values in the tutorials, such as 80 steps/mm at 1/16 and a 1,370 mm belt loop for the camera slider.

A study reads the assembly and never changes it. Results are recomputed after a parameter change, not saved. The limit on ratio error is assumed.

**Level.** component · **Realizes.** F-MOT-1, F-MOT-2, F-MOT-3, F-MOT-4

| | Statement |
|---|---|
| P1 | provides: links and drives — gear, belt, lead screw and rack ratios between joints, and a motor on a joint |
| P2 | provides: `study(mechanism, range, steps)` — joint values per step, collisions and clearances, as a cancellable job |
| P3 | provides: generators — gear pair, belt and pulley, rack, cam, bevel and worm, with their joints and link |
| P4 | provides: linkage check — type, swing angle and suggested lengths, and bars made from the sketch |
| P5 | provides: drive figures — belt length, steps per mm, steps per degree, and the spring or lift hardware match |
| U1 | uses A-ASM-1 — joints, transforms and interference at each step |
| U2 | uses A-EVAL-1 — registers gear, pulley and cam feature types |
| U3 | uses A-DOC-1 — commands for links, drives and studies |
| U4 | uses A-LIB-1 — motors, pulleys, belts and lift hardware |
| K1 | A link MUST keep its ratio exactly: after any number of turns the driven joint is where the ratio says, within 1e-6 of a turn |
| K2 | A study MUST NOT change the document |
| K3 | A drive MUST stop at a joint's limits and report which limit was reached |

---

#### A-CAM-1 — Toolpath engine

Works out how to cut a part. A job names a machine, its stock and one or more setups; a setup has a side, a zero and an ordered list of operations. Machining intent already on the model (a pocket, a hole, engraved text) becomes operations by itself (SRC-15#p53-54).

Toolpaths for pockets and outlines come from offsets that the engine works out itself from the lines and arcs of the shape; every offset is measured from the edge of the part, so errors do not add up, and no library is needed. A V-carve follows the middles of the largest circles that fit between the edges of the shape, and the size of each circle says how deep the bit goes there. Holes are drilled, bored round and round, tapped or sunk from their axis and width in the model. A relief is a body in the model, made by the module `carving`; it has nothing to do with the height map of a circuit board, which corrects the depth of an isolation cut. Cutting a relief and 3D finishing are not built: they will use a drop-cutter over a height field, planned on OpenCAMLib after it has been evaluated (SRC-15#p43). Circuit boards go through the same engine: copper, drill and outline layers become isolation, drill and outline operations (SRC-15#p7).

For every operation the component recommends a tool from the space's library with a one-line reason, and fills in feeds and speeds for the tool, material and machine. Every toolpath is a list of moves in the setup's coordinates; nothing about a particular controller is known here. The 0.01 mm gouge limit is assumed; the time budgets come from SRC-15#p56.

**Level.** component · **Realizes.** F-CAM-1, F-CAM-2, F-CAM-3, F-CAM-7, F-CAM-8

| | Statement |
|---|---|
| P1 | provides: the view `toolpaths` — for each operation its moves, layers, time, warnings and the places that the bit does not reach, or the reason why there is no path; cancellable, and only what changed is worked out again; built for every cut from above with a flat, a pointed or a drilling bit, pin holes included, and for the isolation of a circuit board; not for reliefs, which a job names as left uncut |
| P2 | provides: operations from model features, and the explanation of each |
| P3 | provides: tool recommendation with its reason, and feeds and speeds in Gentle, Normal and Fast |
| P4 | provides: two-sided setups — the commands `add_setup` and `change_setup` with flip axis and registration pins, the pin alignment check, and the views `setup_turn`, which gives the turn as words and pictures, and `side_export`, which draws one side as DXF or SVG |
| P5 | provides: reliefs — the commands `add_carved_relief` and `edit_carved_relief`, which make a body from a depth picture, flat or round a cylinder or a cone; the view `depths_of_model`, which makes a depth picture of a body or an imported mesh beside the rebuild, and `depths_of_relief`, which gives back the one that a relief was made from; a job does not cut them yet |
| P6 | provides: board milling job — isolation per side, one drill operation per hole size, and outline with tabs last: the commands `import_board` and `add_board_job`, and the views `board_import`, which says what the files hold before anything is made, and `board_milling`, which gives the width of a cut, the narrow gaps and what would fit; from imported files, not yet from a board of the project |
| P7 | provides: machining jobs — the commands that add, change and delete jobs, setups and operations, and the views `jobs` and `job_plan`, which work out the blank, the zero, the reach of the machine and the reasons a job is not ready |
| P8 | provides: the tool library of starter, space and member bits, the view of which bit suits a cut, and the command `renumber_tools` |
| U1 | uses A-DOC-1 — job, setup and operation commands |
| U2 | uses A-EVAL-1 — the finished and as-cast shapes and their machining intent |
| U3 | uses A-KERN-1 — face outlines, sections and surface meshes |
| U4 | uses A-PROF-1 — machine limits, tool library and presets |
| U5 | uses A-ELEC-1 — copper, drill and outline layers, and the design check result |
| U6 | uses A-XCH-1 — copper layers imported from SVG or DXF |
| K1 | 2.5D operations MUST be recomputed in under 2 s after a model edit |
| K2 | A 300 × 300 mm relief at 0.1 mm resolution SHOULD finish in under 60 s, in the background, and MUST be cancellable |
| K3 | A toolpath MUST NOT cut into the finished part by more than 0.01 mm |
| K4 | A space where the tool does not fit MUST be reported, not skipped silently |
| K5 | A board with an unresolved design check error MUST NOT get a job that can be posted |

---

#### A-CAM-2 — Stock simulation

Shows and checks a whole job before any G-code leaves the app. The stock is a height field; each move lowers it by the shape of the tool. Playing the job back shows material coming off at 60 frames per second on the space's PCs (SRC-15#p43, SRC-15#p56).

The checks are what make posting safe: cutting into the model, material left behind, a rapid move through stock, a tool that is too short, a move outside the machine's travel. They are computed in the core from the moves and the height field, so the same job gives the same warnings on every computer and in CI, where there may be no graphics card. The graphics card is used only for playback (assumed split: the sources ask for a GPU height field and do not say where the checks run).

The warnings are the gate: the G-code post refuses a job while any of them is an error.

**Level.** component · **Realizes.** F-CAM-4, F-CAM-5, F-CAM-7

| | Statement |
|---|---|
| P1 | provides: `simulate(job)` — warnings and errors per operation, remaining stock and run time |
| P2 | provides: playback data — the stock height field and tool position at any moment, for the viewport |
| P3 | provides: run-time estimate per operation and per setup |
| P4 | provides: workholding check — clamp contact on the as-cast shape, with thin and rough faces |
| U1 | uses A-CAM-1 — toolpaths, stock and setups |
| U2 | uses A-PROF-1 — travel, feeds and tool geometry |
| K1 | Gouges, rapid moves through stock and moves outside travel MUST be errors; uncut material MUST be a warning |
| K2 | Warnings MUST be computed without a graphics card and MUST be the same on every platform |
| K3 | A simulation result MUST be marked out of date as soon as the job, tool, machine or model it used changes |

---

#### A-CAM-3 — G-code post

Writes the G-code. Toolpaths become generic RS-274, which all the space's machines accept, through a template per controller dialect (SRC-15#p34, SRC-15#p55). G-code can break a machine or hurt someone, so this component is built to refuse: it posts nothing while the simulation is missing, out of date or shows an error, and nothing for a machine whose travel is unknown (SRC-15#p56).

Each file starts with a commented summary of tools, setups, stock and zero. A dry run raises Z so the machine cuts air; it is on by default for a member's first job on a machine.

Tool changes follow the machine profile. A machine that changes tools inside a job gets one file per setup (per side, for a board) with the changes inside it; a machine that cannot gets one file per tool. The post never writes a Z offset of its own across a change. The commands for a change are data in the machine's dialect template.

**Level.** component · **Realizes.** F-CAM-5, F-CAM-6, F-CAM-8

| | Statement |
|---|---|
| P1 | provides: `post(job, options)` — one or more G-code files with names, or the reasons posting is blocked |
| P2 | provides: setup sheet — tools, stock, zero, flip direction and run time, as a printable page |
| P3 | provides: air-cut test file for the machine setup wizard — a square, a circle and a Z move |
| P4 | provides: dialect templates — header, units, arcs, tool change and end, as data files |
| U1 | uses A-CAM-1 — moves, tools and setups |
| U2 | uses A-CAM-2 — the simulation result that allows posting |
| U3 | uses A-PROF-1 — travel, tool-change method and dialect of the machine |
| U4 | uses A-DRW-1 — layout of the setup sheet |
| K1 | A file MUST NOT be written while the simulation is missing, out of date or has an error |
| K2 | Every move MUST lie inside the machine's travel, and a machine without measured travel MUST NOT be posted to |
| K3 | Every file MUST begin with comments naming the tools, setup, stock and zero, and MUST set units and positioning mode before the first move |
| K4 | Around a tool change the post MUST retract to safe height and stop the spindle, and MUST NOT write a tool length or Z offset for a machine that re-measures Z |
| K5 | A dialect template MUST be data; it cannot switch off the checks in K1 and K2 |

---

#### A-ELEC-1 — Netlist and board model

The electronics module. One project has one netlist: the list of which pins are connected. Boards, breadboards and the schematic are views that each hold only placement and copper or wires; a connection changed in one view is changed in the netlist, and the other views show the difference as an airwire still to make or an extra connection to remove (SRC-15#p45).

A board can be drawn here (one or two layers), built on a breadboard, perfboard, stripboard or bus-pattern board, or linked from KiCad as a read-only reference that reloads when its file changes. A linked board is found by path and content hash, and its holes and connectors keep their names over a reload so that joints survive (SRC-15#p45). Either way the result is a part with component bodies, so enclosures work the same for all of them.

The module also derives wiring lists, pin maps, build sheets and machine configuration files, and runs the design check: clearance, width, unconnected pins and safety rules such as an E-stop wired only to a pin.

**Level.** component · **Realizes.** F-ELEC-1, F-ELEC-2, F-ELEC-3, F-ELEC-5, F-ELEC-6, F-ELEC-7, F-ELEC-8, F-ELEC-9, F-CAM-8

| | Statement |
|---|---|
| P1 | provides: project netlist — nets, pins and part ratings, with a JSON export for other tools |
| P2 | provides: boards and proto boards — placement, traces, vias, wires, bridges, strip cuts and jumpers, with connectivity of every hole |
| P3 | provides: view differences — connections still to make and connections the netlist does not have |
| P4 | provides: design check — clearance, width, shorts, unconnected pins, part safety rules, with a fix for each |
| P5 | provides: KiCad link — outline, holes, component bodies and connectors, reloaded when the file changes |
| P9 | provides: the common form of a board — outline, thickness, holes, and components with place, height, ports and warmth, from which its solid and later its enclosure are made |
| P6 | provides: board to 3D and enclosure features — standoffs, port cutouts and lid, for drawn, linked and measured boards |
| P7 | provides: wiring list, pin map, build sheet and machine configuration export |
| P8 | provides: copper, drill and outline layers for milling |
| U1 | uses A-DOC-1 — electronics commands |
| U2 | uses A-EVAL-1 — registers board and enclosure feature types |
| U3 | uses A-LIB-1 — electronic parts, footprints and proto board hole maps |
| U4 | uses A-PROF-1 — milling bit limits that set trace width and clearance; until the machine's bits are kept, the bit is typed at the board |
| U5 | uses A-ASM-1 — part positioning constraints and case openings |
| U6 | uses A-MOT-1 — steps per mm, steps per degree and travel limits for the machine configuration |
| U7 | uses A-DRW-1 — 1:1 build sheet and schematic graphics |
| U8 | uses A-XCH-1 — STEP import when a KiCad file cannot be read |
| K1 | A project MUST have exactly one netlist, and every view MUST read and change connections only through it |
| K2 | A view MUST NOT be rewired silently; a difference is shown as an airwire or an extra-connection marker |
| K3 | A linked KiCad board MUST NOT be edited or written to; only a copy can be edited |
| K4 | A KiCad reload MUST keep the identity of holes and connectors that still exist |
| K5 | Boards MUST have one or two copper layers |

---

#### A-ELEC-2 — Automatic layout and routing

Places parts and routes traces so that a member's tested breadboard becomes a board that can be milled. Placement starts from the breadboard arrangement, moves only parts and directions that are free, and leaves fixed parts alone (SRC-15#p32). Routing is a grid maze router for single-sided through-hole boards, small enough to run live while a part is dragged; when a trace has no path it adds a jumper rather than giving up (SRC-15#p45, SRC-28#p13).

The same router helps with hand routing: route assist runs one net at a time and pushes neighbouring traces aside within the clearance. Hand-drawn and locked traces are never moved.

The quality of automatic placement is a known risk, so a short spike on the tutorial boards comes first (SRC-15#p62). Double-sided boards are routed by hand in version 1. Freerouting could be run as a separate program through its file format, but it is GPL and no stage includes it.

**Level.** component · **Realizes.** F-ELEC-2, F-ELEC-4

| | Statement |
|---|---|
| P1 | provides: `place(board, seed, priority)` — positions for the free parts |
| P2 | provides: `route(board, nets)` — traces and jumpers, and the connections it could not make with what is in the way |
| P3 | provides: route assist — one net with push-and-shove, as a preview |
| P4 | provides: live re-route — the nets of a moved part, while it is being dragged |
| P5 | provides: result card — connections made out of total, jumpers, board size and design check |
| U1 | uses A-ELEC-1 — netlist, boards, rules and design check |
| U2 | uses A-ASM-1 — which directions each part is free to move in |
| K1 | Placed and locked parts and locked traces MUST NOT be moved |
| K2 | The same board, seed and settings MUST give the same result |
| K3 | Every trace it makes MUST meet the board's width and clearance rules |
| K4 | Layout MUST run on a worker thread and MUST be cancellable; a cancelled run leaves the board unchanged |
| K5 | GPL routing code MUST NOT be linked into HackCAD |

---

#### A-REND-1 — Viewport renderer

Draws the 3D view. It is one renderer written against the WebGPU interface and run through Dawn, which uses Direct3D 12 on Windows, Metal on macOS and Vulkan on Linux; the browser's own WebGPU will serve the web version (SRC-15#p44, SRC-17#p4). It takes a window handle from the shell and meshes from the C interface, so it belongs to neither and can be reused by every shell.

It draws shaded faces and edge lines, ghost previews, sketch overlays, section cuts, see-through parts, materials, toolpaths and the stock during simulation. It answers what is under the pointer by face and edge name. It also draws off-screen: a fixed three-quarter view of each history step for the step pictures (SRC-15#p45), file thumbnails, and captures for tests.

Large models are kept smooth by drawing repeated parts once with many transforms and by switching distant parts to lighter meshes.

**As built.** `src/render` holds the camera, the scene with its picking (neither knows WebGPU), the flat drawings of grids and sketches (`drawing.*`), the search for the edges that the bottom view shows as ghosts (`ghosts.*`), which reads the meshes only, and `renderer.cpp`, the only file that knows WebGPU and Dawn. A view is a camera, a size, an interface scale, a style, the hovered and selected items, up to 24 layers, and areas and pictures over the model; the shell draws its view cube, axis widget and other labels as such pictures and areas. The view also says which of the four displays is used and which bodies are in front of the selection; these are found by `in_front.*`, which reads the meshes only and may run on any thread. Materials wait for their stage. A body in a scene is a mesh and a placement (`placement.h`), so all placings of a part share one mesh, its lighter levels and its buffers on the graphics device; each placing is still a drawing call of its own.

**Level.** container · **Realizes.** F-VIEW-1, F-VIEW-2, F-VIEW-3, F-VIEW-4, F-VIEW-6, F-HIST-3, F-HIST-5, F-FEAT-2, F-CAM-4

| | Statement |
|---|---|
| P1 | provides: `start(window)` and `draw(scene, view)` — draw into a window the shell owns, at the size and scale given with each view |
| P2 | provides: scene — bodies, each a mesh and where it stands, so that many placings share one mesh, with the hovered and selected items, the origin planes, and layers (grids, sketch lines and fills), areas and pictures laid over the model; ghosts of the top's edges in the bottom view; a ghost preview as one more body drawn translucent; a colour of its own for a body, see-through when it is (a reference is neutral grey at 40 %), each pixel mixed once; four displays (shaded, shaded with edges, wireframe, x-ray); what is in front of the selection faint and with dashed edges; toolpaths and height fields are not built yet |
| P3 | provides: camera — orbit, pan, zoom, trackball turning and tilt, standard views, perspective and orthographic; linked cameras are not built yet |
| P4 | provides: `pick(camera, size, point)` of the scene — the vertex, edge or face under the pointer by name, the point of a face, the bodies inside a rectangle, all that is under a point from the front to the back, and which bodies are in front of others |
| P5 | provides: `picture(scene, view)` — off-screen pictures, used by tests and where there is no display window; the history step pictures are drawn this way (R-HIST-011); file thumbnails are not built yet |
| U1 | uses A-API-1 — meshes, edge polylines, overlays and simulation frames |
| K1 | The renderer MUST only use the WebGPU interface; no direct Direct3D, Metal, Vulkan or OpenGL calls |
| K2 | The view MUST run at 60 frames per second with 500,000 triangles on the hardware floor, using lighter meshes beyond that |
| K3 | The renderer MUST NOT compute or change geometry |
| K4 | If no suitable graphics device is found, the app MUST say so in plain words and keep the document safe; it MUST NOT crash |
| K5 | A lost graphics device MUST be recreated without losing the document |

---

#### A-UI-1 — Qt desktop shell

The desktop app people see: one window with the workspace tabs, toolbar, model tree, library rail, properties panel, history bar, hint bar and status bar, all standard Qt 6 widgets around the viewport (SRC-16#p3-5, SRC-17#p6). It decides how things look and which command a click sends. It decides nothing about geometry, parameters or files.

The shell is thin on purpose. Every rule lives in the core, so that an iPad app or a different toolkit costs only user-interface work, and so that tests of the rules need no window (SRC-17#p7). What the shell shows comes from events and queries; which tools, shelves and units it offers comes from the type profile.

Things that belong to the operating system also live here: file dialogs, the credential store, the network connection used to send a problem report, key bindings, and display scaling. All text the user reads goes through Qt's translation system, and every control has an object name, which the acceptance scripts use to find it.

**As built.** The shell is the folder `src/shell`, one Qt class or a small group of them per part of the screen: the window and its workspace frame, the toolbar and its groups, the model tree, the side panels and rails, the parameters panel, the status bar, the start screen, the viewport with its corner (view cube, axis widget and the row of icon buttons), the sketch bar, tools and edits, the settings and type dialogs, the command search, and the tester reports with the report dialog. Under 1440 px (at 100 %) the side panels become rails. The viewport draws through A-REND-1 into its own window, or into a picture where there is no display (as in most tests and under Wayland). What works in it on top of the camera, so far the open sketch, its selecting, its drawing tools and its edits, is a layer of the view: the view asks its layers in one fixed order about a press, a key and a click, draws them in the opposite order, and does itself what none of them takes. A press belongs to the layer that took it until the button is up, and a layer that is deleted is taken off the view. The corner and the camera keys belong to the view itself. Screens carry the names of the clauses of their design as object names (R-APP-915). The library rail lists the shelves of the project's type; the history timeline stands in the model tree; the properties of most features are not built yet. The workspace frame arranges the regions; its top row is built from parts of their own: the workspace tabs with the camera place kept per workspace (`workspace_tabs.*`), the project type button with its menu (`type_chip.*`), and the library rail (`library_rail.*`). What floats over the view, the fields beside a drawn shape, the field of a size, the conflict card and the repair card, shares one base, `FloatingCard` (`floating_card.*`): a card on the background of fields with a native window of its own where it needs one, clicks that are not the view's, and for a card of buttons the focus going round the buttons it names with Tab and the arrow keys, and a line of 2 px in a colour the card gives (#222).

What a feature adds to the window is a mode: one class that answers what the hint bar and the properties panel say while it works, which bar it brings, what Esc does for it and what it adds to the search and the menus, and one line where the window builds its modes. The window and its frame ask whichever modes are registered, and a mode that goes away takes itself off the window, so a new feature changes none of the window's own code. What the hint bar and the properties panel say when no other mode has a say, the active tool, the hints of selecting and the names of what is selected, is itself a mode (`model_selection_mode.*`), the last in the list whatever joins later, so the frame only asks and shows.

Inside the open sketch (P6) the tools come in families, the tools that draw, the edits, Dimension and Project, and each family implements one interface, `SketchTool` (`sketch_tool.h`): whether a tool is one of its own, which is on, switching it on or off, Esc, Enter, the hint, the sketch it works in and whether it takes the selection. The sketch mode keeps them in one ordered list and asks them in turn, so the order decides what Esc and Enter do; a new family adds itself to that list and changes none of the mode's own code. Where a sketch lies is asked by a part of its own, `SketchPlacement` (`sketch_placement.*`), a layer of the view under the open sketch: it lights the face or origin plane under the pointer, takes the click, offers a plane through a face that does not fit, makes the sketch or moves the open one there, and tells the sketch mode, which asks it whether a place is being picked. Its `Target` and `targetAt()`, what a click in the view lands on, are there for the next tools that ask for a face.

The cards (P9) are the conflict card (`sketch_clash_card.*`, R-SKT-023 and R-SKT-024), the repair card (`repair_card.*`, `repair_mode.*`, R-HIST-006) and the strip with its Fix button (`rebuild_mode.*`, R-HIST-003); the label of the bottom view and its ghosts of the top come from `bottom_view.*` (R-VIEW-004), whose search runs on a thread of its own and whose result is dropped when the scene has changed since. The model that the shell shows is held by `project.*`, which alone copies what the core's events say; the core's rebuild thread wakes it with `hc_on_rebuild`, and the window reads the events on its own thread, which `onWindowThread()` (`window_thread.h`) asserts in each of its read functions. Work that the shell itself starts beside the window goes through one template, `LatestJob` (`latest_job.h`, #183), which keeps K6 for it: `start()` cancels the job before it, the work gets its input and a token and touches nothing of the window's, and the result is handed over on the window's thread, once, only when no newer `start()` or `cancel()` came and the owner's `isCurrent()` still holds for the input it was made for; no thread is detached, the destructor joins them. The bottom view is its first user; the conflict card is the second (`sketch_rules.*`, #177): the card opens with the first way out, which the window reads at once, and the other ways are read with `hc_read_apart` on a job whose input is the number of the question and the copy that the core took; it counts only while that question is open, a choice or Esc cancels it, and the ways that come are added to the card without moving the focus.


The names of the workspace tabs are shortened by `WorkspaceTabs` itself (`shownText()`): whole while the name and its padding fit as `tabSizeHint()` measures them, otherwise as many letters and "…" as fit, at least the first letter; its least width is the first letter and "…" (#189), so that the top row fits 1280 px at 200 % with letters three times as wide.

The history timeline is one class, `Timeline` (`timeline.h`), in several source files: `timeline.cpp` builds the bar and its steps and holds the commands and the menu; `timeline_input.cpp` (#356) is what the pointer and the keys do on a step and the rollback bar, with the dragging of both; `timeline_history.cpp` parses the view `history`, which `Project::history()` reads once for each change of the document and keeps for the timeline, the banner of a step opened again and the Used by strip (#372); the button of a step is a class of its own (`timeline_step.*`).

How a card over the view stays off the cube and the buttons in the corner is part of `FloatingCard` (#357): `keepClearOf()` names what to keep off, and `moveClearOfCorner()` places the card below it, or else to its left. The named features card and the question of a dropped sketch or part use it; each still sizes itself and chooses where it would like to stand.

**Level.** container · **Realizes.** F-TYPE-1, F-TYPE-3, F-TYPE-5, F-VIEW-5, F-APP-5, F-APP-3, F-LIB-3

| | Statement |
|---|---|
| P1 | provides: application window — start screen, workspaces, panels, dialogs and the 12 shell regions |
| P2 | provides: tools as interaction — select, preview, commit; each turned into commands |
| P3 | provides: platform services — credential store, HTTPS transport, file dialogs and shortcuts |
| P4 | provides: stable object names for every control, for tests and screen readers |
| P5 | provides: 3D view controls — the view cube or axis widget with the row of icon buttons under it (switch, Pan, Orbit, projection, display mode), keys and gestures for the camera, and selection by click and box |
| P6 | provides: sketch drawing and editing — the sketch bar, tools, typed sizes, hint bar messages and the lost-face banner, turned into sketch commands |
| P7 | provides: parameters panel and `=name` value fields, settings (theme, interface scale, units, repository of tester reports) and the report form with its token handling |
| P8 | provides: modes of the workspace — each mode (the open sketch, the parameters panel, and those that later issues add) says for itself what the hint bar and the properties panel show, which bar it has, what Esc does for it and what it adds to the search and the menus; the window asks the registered modes and names none of them |
| P9 | provides: cards at the model — the conflict card of a rule that cannot hold, the repair card of a step with a lost or likely reference, the strip above the 3D view that says which step could not be built, and the label of the bottom view; each is placed beside what it talks about, leaves the camera free and answers to the keyboard |
| U1 | uses A-API-1 — commands, events and queries |
| U2 | uses A-REND-1 — the viewport and off-screen pictures |
| K1 | The shell MUST reach the core only through the C interface; it MUST NOT include a core or kernel header |
| K2 | The user-interface thread MUST NOT wait for a rebuild, a simulation, an export or the network |
| K3 | The shell MUST work without a network and MUST NOT send anything without the user asking |
| K4 | Every user-visible string MUST be translatable, and every control MUST have an object name and an accessible name |
| K5 | Qt MUST be linked dynamically, using only modules available under the LGPL |
| K6 | A result of work that the shell has started on a thread of its own MUST be shown only when no newer request has been made since and it still belongs to what is on screen; no widget MUST be touched from that thread |

---

#### A-HELP-1 — Hints, error coach and tutorial engine

Teaches the app from inside it. It works out the next sensible step in one sentence for the hint bar, turns a failed feature or a refused rule into an explanation with a fix, feeds the step cards of guided mode, and runs the built-in ten-minute tutorial for each project type (SRC-15#p18, SRC-16#p5-6).

Hints and tutorials are data: text with a condition on the document and the active tool, such as "a closed region is selected and no feature is open". The component only evaluates those conditions, so wording can be changed and translated without touching code, and the same checks tell the tutorial when a step is done.

**As built (#9, #140).** The component is in two places. What failed and how to mend it is worked out in the core, because that depends on the model. What a tool still needs depends on what the member has picked and typed before anything is in the model, so the step lists, the counting of uses and the choice between the full and the short hint are in the shell. The steps, the short forms and the end of each tool are one table with translatable texts; each mode answers only whether a pick that a step names is there. The full hints are translatable too, but are still written beside the tool that shows them. The tutorials are not built yet.

**Level.** component · **Realizes.** F-APP-4, F-TYPE-4

| | Statement |
|---|---|
| P1 | provides: `hint(state)` — one sentence for the current tool and selection |
| P2 | provides: `coach(problem)` — what went wrong, why, and one or more fixes that can be run as commands |
| P3 | provides: guided step cards, and which tools a user no longer needs them for |
| P4 | provides: tutorial runner — steps, completion checks and progress |
| U1 | uses A-DOC-1 — the model state that conditions test |
| U2 | uses A-EVAL-1 — feature failures and lost references |
| U3 | uses A-SOLV-1 — conflicts and free directions in a sketch |
| U4 | uses A-PROF-1 — the tutorial and guided defaults of a project type |
| K1 | Hint, coach and tutorial text MUST be data with translatable strings, not code |
| K2 | Every failure the core can report MUST have a coach message in plain words |
| K3 | A suggested fix MUST NOT be applied until the user chooses it |

---

#### A-RPT-1 — Problem report sink

Lets a tester report a problem from inside the app. A pure function builds the report from a title, the tester's notes and a system block (app version and build, OS, graphics card and driver, active workspace); the preview shows exactly the text that will be sent (SRC-17#p8, SRC-29#p8).

Where the report goes is behind one interface. The first sink files a GitHub issue labelled `tester-report`, using the tester's own token; a relay on the space's NAS can replace it later without changing the form. The default repository is `hackpgh/HackCAD-prototype`, and the name is configuration.

The core has no network code. The sink prepares an HTTPS request and reads the reply; the shell supplies the connection and the token, which stays in the operating system's credential store (assumed split; it avoids adding an HTTP library to the core).

**Level.** component · **Realizes.** F-APP-3

| | Statement |
|---|---|
| P1 | provides: `build_report(title, notes, system)` — the exact text that will be posted |
| P2 | provides: feedback sink interface — `send(report)` with success, the issue link, or the reason it failed |
| P3 | provides: GitHub sink — request and reply handling for creating an issue and its label |
| K1 | The sink MUST NOT send anything that was not shown in the preview |
| K2 | The token MUST NOT be written to a file, a log, a report or the document |
| K3 | A failed send MUST keep the tester's text and give the reason |
| K4 | Reports MUST be text only, with no attachments |

---

#### A-BLD-1 — Build, CI and packaging

Builds, checks and packages HackCAD the same way on a laptop and in CI. CMake builds three things in order: the core library `hackcad_core`, which has no Qt; the renderer; and the Qt app. Libraries come from a vcpkg manifest with one pinned baseline, so every machine builds the same versions (SRC-17#p7).

There is one CMake preset per target: `mac-arm64`, `linux-x64` and `win-x64` from the start, with the iPadOS and WebAssembly builds of the core as smoke builds. Nothing is cross-compiled except WebAssembly; CI runs on macOS, Linux and Windows machines on every push, because development happens on macOS and Linux and Windows problems must show up early (SRC-17#p7-8).

The commands from the project template, `cmake -S . -B build && cmake --build build` and `ctest --test-dir build`, stay valid. Coverage and documentation comments are measured and reported but do not fail a build; that was decided in the plan. Releases 0.1 to 0.3 are unsigned CI builds, and signed installers come with 1.0.


**As built.** The checks of P6 exist because three of the four systems of CI found mistakes that the Mac let pass (#179, #185). The lint is skipped where clang-tidy is not found (CMake looks on the PATH and then in Homebrew's llvm); GitHub's Linux job installs it and must run it. The checks are described on the implementation pages for the build and for CI.

The kernel is built with hidden inline functions (P7, K6) because on Linux an executable exports a weak inline function when a shared library it links also defines it, and the library's calls then bind to the executable's copy; under the sanitizers, a destructor instantiated in the loft code freed the mesher's list nodes through that copy (#30).

**Level.** component · **Realizes.** F-APP-5

| | Statement |
|---|---|
| P1 | provides: CMake targets `hackcad_core`, `hackcad_render` and `HackCAD`, and their test programs |
| P2 | provides: presets `mac-arm64`, `linux-x64` and `win-x64`, and the smoke presets `ios-arm64` and `wasm` |
| P3 | provides: vcpkg manifest with a pinned baseline, and the record of why each library was accepted |
| P4 | provides: CI workflow — build, tests, sanitizers, screenshots, benchmarks and reports |
| P5 | provides: release packages with licence texts, per operating system |
| P6 | provides: portability checks run by `ctest` on every machine that has the tools — `lint` (clang-tidy over `src/`: a variable read after a move, a standard name used without its header), `build.portable_names` (names that POSIX or Windows define), `build.warnings` (a small file for each kind of warning that must fail) and a compile of every header alone; the Mac build also includes the system headers Linux brings in by itself, so that a mistake found only on Linux or Windows fails there too |
| P7 | provides: `hackcad_kernel` built with hidden inline functions (`VISIBILITY_INLINES_HIDDEN`), so that the copies of Open CASCADE's inline functions in the kernel are private to it |
| U1 | uses A-UI-1 — the app that is built and packaged |
| K1 | `hackcad_core` MUST build and pass its tests without Qt and without a display |
| K2 | Every library MUST be pinned, and MUST be added only with a recorded evaluation |
| K3 | LGPL libraries MUST be shipped as shared libraries on the desktop, and GPL code MUST NOT be linked |
| K4 | The code MUST compile without warnings on Clang, with no compiler extensions, and use `std::filesystem` for paths |
| K5 | `cmake -S . -B build && cmake --build build` and `ctest --test-dir build` MUST keep working |
| K6 | `hackcad_kernel` MUST be built with `VISIBILITY_INLINES_HIDDEN`, so that no library calls the kernel's copy of an Open CASCADE inline function, which on Linux an executable would otherwise export and the dynamic linker bind to, with the sanitizers reporting a misaligned `NCollection_TListNode<int>` |

---

#### A-TEST-1 — Acceptance test harness

Proves that the app does what the tutorials say. Each tutorial step becomes a Qt Test script that clicks, drags and types in the real window, then asks the core whether the model is right (SRC-29#p1, SRC-29#p7). A stage is finished when its steps pass on macOS, Linux and Windows.

After each step the script captures the window. The first capture a person accepts becomes the baseline for that step and operating system, and later captures are compared with it inside a small tolerance. The tutorial pictures are drawings made before the app existed, so they are never compared (plan section 0).

Geometry is not judged by eye: core tests (GoogleTest) compare volumes, areas and counts with expected numbers, and exported files are read back and measured. Benchmarks watch the time budgets.

**As built.** The harness is `tests/acceptance` (driver, steps, pictures and the tutorial scripts); baselines are in `tests/acceptance/baselines/<os>`, written only by `tools/baselines.py`. Apart from the tutorials, the Qt Test programs of `tests/shell` open single screens and widgets, and `screens_test` checks each built screen against the element clauses of its design (R-APP-915). What the tests need to know to open a screen (its states, whether it shows the model, how it opens) is one file of its own per screen in `tests/shell/screens/`, which registers it; a new screen adds that file and no line in a shared test or list. What several shell tests do alike is shared, not copied: `app_window.h` opens the main window on a new project, `dialogs.h` acts in the dialog a step opens and answers questions, so a test fails instead of waiting for one nobody expected, `waiting.h` waits for the layout, the keyboard focus, a rebuild, the preview ghosts of a panel and a new picture of the view, and `sketch_window.h` opens a window with a sketch in sketch mode; in the core tests `command_work.h` gives a document commands as a member would. The core tests of the document store are three files that share `document_work.h`: its log, its events, and its walk. The random walk of R-APP-002 TC-1 takes its changes from one file per module of the core in `tests/core/walks/`, so a new feature adds a file there and edits no shared test; `every_example_there_and_back` undoes, redoes and replays the examples of every module, so a new command goes there and back as soon as it has its example. Core tests use GoogleTest; build and tool scripts are tested in `tests/buildsystem`. Coverage and comment reports (`tools/coverage_report.py`, `tools/comment_report.py`) are run on request and never fail a build. The benchmark programs are in `tests/benchmarks`, one program per benchmark, and write their results through `record.h`; `tools/benchmarks.py` runs them for two versions and compares the medians (R-APP-909).


The timing tests (autosave, the conflict card, parameters) judge the bars of their requirements only in optimised builds; in builds with sanitizers, without optimisation and for WebAssembly they hold to a bar relative to what they measure (R-APP-007 TC-2), and `tests/core/timing.h` says which build it is. Tests give the same answer on a busy computer as on a quiet one (#368): a test waits for the thing it needs and not for a fixed time, and a test of speed with a tight limit judges the shortest of a few runs against the unchanged limit of its requirement (`timing::best_within`), since other programs only ever add to a time and what is too slow is so in every run. A test that takes minutes (`clash_wishes.all_440`, R-SKT-023 TC-5) runs only with `HACKCAD_LONG_TESTS=1`. A refactor (#225) means to check that every module that has commands has a walk of its own in `tests/core/walks/`.

**Level.** component · **Realizes.** F-APP-5

| | Statement |
|---|---|
| P1 | provides: step scripts — one test per tutorial step, named after the tutorial and step (so far the tutorials S2, S7 and S8 and a sample) |
| P2 | provides: window driver — finds controls by object name, sends real mouse and key events, waits for a rebuild to finish |
| P3 | provides: state checks — model, parameters and history read through the C interface |
| P4 | provides: capture and compare — window pictures with the viewport included, baselines per operating system, a difference picture, and `tools/baselines.py` to accept them |
| P5 | provides: benchmark programs, and `tools/benchmarks.py` to build and run them for two versions and compare their medians |
| P6 | provides: screen checks — every built screen is compared with the clauses of its design (`tests/shell/screens`, `tools/screen_clauses.py`), and the shell tests drive single widgets with real events |
| U1 | uses A-UI-1 — the window it drives |
| U2 | uses A-API-1 — the state it checks |
| U3 | uses A-REND-1 — viewport pixels for captures |
| U4 | uses A-BLD-1 — test programs and CI |
| K1 | A script MUST act through the user interface and MUST NOT change the model through the C interface |
| K2 | A baseline MUST only change through the accept command, and the change MUST be visible in review |
| K3 | Tutorial images MUST NOT be used as baselines |
| K4 | The C interface SHOULD be fuzzed with random commands and damaged files in CI |

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#116): the common form of a board, and the bit typed at the board for now; as built (#83): hc_measured_plate; as built (#84): metal sizes from two dealers' lists with the alloys they name, the length in the properties of the tool Metal bar, metal kept out of the lists for wood; as built (#116): electronic parts for circuit boards; as built (#102): a body in a scene is a mesh and a placement, so that all placings share one mesh; as built (#107): the four displays, see-through parts and picking through; as built (#166): the count and place limits of a sketch pattern, how its copies behave and which are refused, and how a pattern is stored in the sketch; audit (#402): marks on faces and their symbols; refactor (#373): cutting profiles, saws and printers are loaded by one loader; behaviour unchanged; as built (#90): jobs with the machine by ID and name, the body that is cut and one zero read in each setup; the setup list in the properties panel with buttons for the job; the sources of the Shapeoko's values, and what is still to be compared with the machine; as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are; as built (#81): cut list, order and layout are the views cut_list, cut_list_csv, lumber_order and sheet_layout with the command set_cut_list; the waste is not taken from a profile; as built (#82): the choice, the order and the paper are kept with the project when the plans are exported (C6); a part that cannot be computed gets no page and is named (new C8, TC-4); what counts as a curved edge, templates ticked at first; audit (#402): jobs and tool library as built, unbuilt parts marked; as built (#372): the view history plans the model once per read, and the shell reads it once per change (Project::history); what it gives is unchanged; as built (#107): the row of buttons in the view has the display mode; as built (#102): two flat lists of instances and sub-assemblies, a part made once and placed by a turn and a shift; no joints yet; as built (#103): own solver in space, a set of joints of which none can be left out, one still part per sub-assembly, suggestions for library parts only and as fixed joints, limits of the automatic joints, ends and values as the project keeps them; as built (#368): the tests hold on a busy computer; the autosave test judges the best of up to 24 runs, during the copy and after it on their own; the shared ways to wait and to judge a time are named; as built (#85): tolerances are kept as deviations beside the settings of a feature; which sizes take none; the table of fits names its source; own values, unknown side and sizes that leave the table |
| 0.21.3 | 2026-12-27 | specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses |
| 0.21.2 | 2026-12-27 | as built (#357): one reader for a part that is saved, sent or published, and one way in FloatingCard for a card to stay off the corner of the view; no behaviour change; as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel; A shell includes hackcad/hc_api.h, which includes hackcad/hc_library.h with the declarations of the printer profiles, the libraries and the samples (#355); as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process; as built (#75): cut from stock with grain, live arrow, and kerf and grain from the space's saw profile; as built (#356): the pointer and key handling of the history timeline, with the dragging of steps and of the rollback bar, is in timeline_input.cpp; no behaviour change |
| 0.21.1 | 2026-12-25 | The space library and the shapes of parts (#354); Variants and parameter sets as text (#354) |
| 0.21.0 | 2026-12-25 | as built (#70): the PDF options, the ways to them, and Qt's PDF writer |
| 0.20.18 | 2026-12-22 | as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions |
| 0.20.11 | 2026-12-21 | as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template) |
| 0.20.8 | 2026-12-21 | as built (#306): a shape kept as text in the project is read by HackCAD's own checked reader, never by the kernel's; a damaged one makes its step say so and the project opens |
| 0.20.6 | 2026-12-21 | as built (#53): STEP in and out with AP242 or AP214, one Import step per occurrence, meshes and STEP parts as references with a lock, a move dialog and hiding, files read in a process of their own, and the viewer modules that the kernel's STEP module loads |
| 0.20.5 | 2026-12-21 | as built (#51): STL export with preview and body checks; 3MF, STEP, sketch and sheet formats and opening in a slicer follow with their own issues |
| 0.19.16 | 2026-12-20 | as built (#292): M-FEAT-1 condition is a parameter and a wanted value (#46); A-API-1 lists hc_execute_later and hc_request_rebuild (#35); A-EVAL-1 lists the step types and modules of shell, draft, split, lip, fits, edge profile and conditions (#41, #44, #45, #46, #47) |
| 0.19.9 | 2026-12-19 | as built (#282): the steps of Step::after reach a step by ID in Inputs::left and are read with model_steps::solid_of(); left_by() is gone, and after_ also serves Step::repeats |
| 0.19.8 | 2026-12-19 | audit (#278): test cases backfilled for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11 (tests of #263); A-EVAL-1 as built (Step::after, left_by, preview thread start), A-API-1 hc_wait_rebuild in tests, R-VIEW-002 release attribution |
| 0.17.2 | 2026-12-19 | audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250) |
| 0.17.1 | 2026-12-19 | as built (#39): benchmarks compared with the version before on one runner, in two runs, budgets scaled to the runner |
| 0.12.7 | 2026-12-18 | as built (#232): audit: A-BLD-1 P7 K6 the kernel's inline functions are hidden (#30); R-SKT-046 C9 TC-6 the count and the filter's words shorten (#228) |
| 0.10.38 | 2026-12-17 | as built (#33): step pictures and Split view — the pictures button at the end of the bar, the right pane is the 3D view itself (Part as rolled back), a face click closes the split, hc_fetch_shape_mesh, 128 x 88 in the bar |
| 0.10.32 | 2026-12-17 | as built (#222): the repair card and the conflict card derive from FloatingCard, which holds the clicks, the focus going round the buttons and the 2 px line |
| 0.10.31 | 2026-12-17 | as built (#224): each step type states its sized fields and where its step goes in the plan; plan_of() and params::size_of() read them from the registry |
| 0.10.30 | 2026-12-17 | as built (#226): each module declares in its own tables which commands and views need the bodies and which views are read apart; hc_api.cpp and modules.cpp keep no lists |
| 0.10.28 | 2026-12-17 | as built (#221): audit of the clean-ups #179-#189, #177, #191, #217 and the known gaps #218-#220 |
| 0.10.26 | 2026-12-17 | as built (#177): the conflict card opens with the first way out and the other ways are looked for beside the window (R-SKT-023 C8 and TC-7, DLG-SKETCH-03 E7 and S3, A-API-1 P19 views read apart, A-UI-1 the card as LatestJob's second user) |
| 0.10.23 | 2026-12-16 | as built (#183): background work of the shell goes through LatestJob (latest_job.h); Project's read functions assert the window's thread (window_thread.h) |
| 0.10.22 | 2026-12-16 | as built (#182): the workspace frame's top row, type button and library rail are classes of their own, the default hint and properties are the last mode, and the floating fields share one base |
| 0.10.21 | 2026-12-16 | as built (#188): choosing where a sketch lies is a layer of its own, SketchPlacement, that the sketch mode asks and that tells it by signals |
| 0.10.20 | 2026-12-16 | as built (#181): the families of sketch tools implement one interface, SketchTool, and the sketch mode asks them in one ordered list |
| 0.10.19 | 2026-12-16 | as built (#187): the tests of the document store are three files, and the random walk takes its changes from one file per module in tests/core/walks/ |
| 0.10.18 | 2026-12-16 | as built (#186): each core module offers its commands and views as tables, joined from the list of modules in src/core/modules.cpp |
| 0.10.17 | 2026-12-16 | as built (#180): the commands and views of sketches share their argument helpers and their opening |
| 0.10.16 | 2026-12-16 | as built (#184): what several tests do alike is shared in test fixtures (app window, dialogs, waiting, sketch window, command work) instead of copied |
| 0.10.15 | 2026-12-16 | as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built |
| 0.10.12 | 2026-12-16 | as built (#36): the bottom view has the front at its upper side, dotted outlines and dashed pockets, and no ghosts of an outdated model |
| 0.10.11 | 2026-12-16 | as built (#27): a worker thread rebuilds only what changed and keeps the last good model |
| 0.10.8 | 2026-12-16 | as built (#19): the conflict card; several rules go together where no single one settles a clash, the other ways are in a menu of their own button, and the wording of the sentences and notes |
| 0.10.7 | 2026-12-16 | as built: how a screen is opened by the tests that look at all screens is registered in one file per screen (#171) |
| 0.10.6 | 2026-12-16 | as built (#18): the arrows (one for each direction, at most 12, none for a size), the words in the hint bar, Lock position on a shape or an empty place, the rebuild time after the message of the status bar, and what the solver says of whole shapes |
| 0.10.5 | 2026-12-16 | as built (#172): the modes of the workspace say for themselves what the hint bar, the properties panel, the bars, Esc, the search and the menus show; the window asks them and names none |
| 0.10.3 | 2026-12-15 | as built (#170): the solver's files are solver.cpp, gcs_model.h/.cpp, gcs_rules.*; one place for the rules of a constraint type |
| 0.10.2 | 2026-12-15 | as built (#169): what works in the 3D view is a layer of it, asked in one fixed order |
| 0.10.1 | 2026-12-15 | audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8 |
| 0.8.0 | 2026-12-15 | as built (#13): the benchmark comparison is a Python build test, build.benchmarks; the timing test is skipped in sanitizer and unoptimised builds |
| 0.5.0 | 2026-12-14 | audit 1 (#146): hc_save and hc_open use the .hackcad file; R-APP-003 prose |
| 0.4.3 | 2026-12-14 | as built (#6): the names of the functions for drawing, picking and pictures |
| 0.4.2 | 2026-12-14 | as built (#5): functions for newer files, recovery data and the save state; as built (#5): a newer file is saved with its version kept, as R-APP-006 C5 says; no shape cache yet |
| 0.3.4 | 2026-12-14 | as built (#3): undo, redo, the schema version, and one schema file built into the core; as built (#3): snapshot of the current document, preview, and groups as one step |
| 0.3.3 | 2026-12-14 | as built (#4): hc_last_error and hc_free_mesh; as built (#4): the library contains Open CASCADE's viewer modules, HackCAD does not load them |
| 0.3.1 | 2026-12-14 | as built (#1): hc_app_name gives the shell the app's name |
| 0.3.0 | 2026-12-14 | The Genmitsu is out of scope until its controller exists (SRC-32) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.3 | 2026-12-27 | specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses |
| 0.21.2 | 2026-12-27 | as built (#357): one reader for a part that is saved, sent or published, and one way in FloatingCard for a card to stay off the corner of the view; no behaviour change; as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel; A shell includes hackcad/hc_api.h, which includes hackcad/hc_library.h with the declarations of the printer profiles, the libraries and the samples (#355); as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process; as built (#75): cut from stock with grain, live arrow, and kerf and grain from the space's saw profile; as built (#356): the pointer and key handling of the history timeline, with the dragging of steps and of the rollback bar, is in timeline_input.cpp; no behaviour change |
| 0.21.1 | 2026-12-25 | The space library and the shapes of parts (#354); Variants and parameter sets as text (#354) |
| 0.21.0 | 2026-12-25 | as built (#70): the PDF options, the ways to them, and Qt's PDF writer |
| 0.20.18 | 2026-12-22 | as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions |
| 0.20.11 | 2026-12-21 | as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template) |
| 0.20.8 | 2026-12-21 | as built (#306): a shape kept as text in the project is read by HackCAD's own checked reader, never by the kernel's; a damaged one makes its step say so and the project opens |
| 0.20.6 | 2026-12-21 | as built (#53): STEP in and out with AP242 or AP214, one Import step per occurrence, meshes and STEP parts as references with a lock, a move dialog and hiding, files read in a process of their own, and the viewer modules that the kernel's STEP module loads |
| 0.20.5 | 2026-12-21 | as built (#51): STL export with preview and body checks; 3MF, STEP, sketch and sheet formats and opening in a slicer follow with their own issues |
| 0.19.16 | 2026-12-20 | as built (#292): M-FEAT-1 condition is a parameter and a wanted value (#46); A-API-1 lists hc_execute_later and hc_request_rebuild (#35); A-EVAL-1 lists the step types and modules of shell, draft, split, lip, fits, edge profile and conditions (#41, #44, #45, #46, #47) |
| 0.19.9 | 2026-12-19 | as built (#282): the steps of Step::after reach a step by ID in Inputs::left and are read with model_steps::solid_of(); left_by() is gone, and after_ also serves Step::repeats |
| 0.19.8 | 2026-12-19 | audit (#278): test cases backfilled for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11 (tests of #263); A-EVAL-1 as built (Step::after, left_by, preview thread start), A-API-1 hc_wait_rebuild in tests, R-VIEW-002 release attribution |
| 0.17.2 | 2026-12-19 | audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250) |
| 0.17.1 | 2026-12-19 | as built (#39): benchmarks compared with the version before on one runner, in two runs, budgets scaled to the runner |
| 0.12.7 | 2026-12-18 | as built (#232): audit: A-BLD-1 P7 K6 the kernel's inline functions are hidden (#30); R-SKT-046 C9 TC-6 the count and the filter's words shorten (#228) |
| 0.10.38 | 2026-12-17 | as built (#33): step pictures and Split view — the pictures button at the end of the bar, the right pane is the 3D view itself (Part as rolled back), a face click closes the split, hc_fetch_shape_mesh, 128 x 88 in the bar |
| 0.10.32 | 2026-12-17 | as built (#222): the repair card and the conflict card derive from FloatingCard, which holds the clicks, the focus going round the buttons and the 2 px line |
| 0.10.31 | 2026-12-17 | as built (#224): each step type states its sized fields and where its step goes in the plan; plan_of() and params::size_of() read them from the registry |
| 0.10.30 | 2026-12-17 | as built (#226): each module declares in its own tables which commands and views need the bodies and which views are read apart; hc_api.cpp and modules.cpp keep no lists |
| 0.10.28 | 2026-12-17 | as built (#221): audit of the clean-ups #179-#189, #177, #191, #217 and the known gaps #218-#220 |
| 0.10.26 | 2026-12-17 | as built (#177): the conflict card opens with the first way out and the other ways are looked for beside the window (R-SKT-023 C8 and TC-7, DLG-SKETCH-03 E7 and S3, A-API-1 P19 views read apart, A-UI-1 the card as LatestJob's second user) |
| 0.10.23 | 2026-12-16 | as built (#183): background work of the shell goes through LatestJob (latest_job.h); Project's read functions assert the window's thread (window_thread.h) |
| 0.10.22 | 2026-12-16 | as built (#182): the workspace frame's top row, type button and library rail are classes of their own, the default hint and properties are the last mode, and the floating fields share one base |
| 0.10.21 | 2026-12-16 | as built (#188): choosing where a sketch lies is a layer of its own, SketchPlacement, that the sketch mode asks and that tells it by signals |
| 0.10.20 | 2026-12-16 | as built (#181): the families of sketch tools implement one interface, SketchTool, and the sketch mode asks them in one ordered list |
| 0.10.19 | 2026-12-16 | as built (#187): the tests of the document store are three files, and the random walk takes its changes from one file per module in tests/core/walks/ |
| 0.10.18 | 2026-12-16 | as built (#186): each core module offers its commands and views as tables, joined from the list of modules in src/core/modules.cpp |
| 0.10.17 | 2026-12-16 | as built (#180): the commands and views of sketches share their argument helpers and their opening |
| 0.10.16 | 2026-12-16 | as built (#184): what several tests do alike is shared in test fixtures (app window, dialogs, waiting, sketch window, command work) instead of copied |
| 0.10.15 | 2026-12-16 | as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built |
| 0.10.12 | 2026-12-16 | as built (#36): the bottom view has the front at its upper side, dotted outlines and dashed pockets, and no ghosts of an outdated model |
| 0.10.11 | 2026-12-16 | as built (#27): a worker thread rebuilds only what changed and keeps the last good model |
| 0.10.8 | 2026-12-16 | as built (#19): the conflict card; several rules go together where no single one settles a clash, the other ways are in a menu of their own button, and the wording of the sentences and notes |
| 0.10.7 | 2026-12-16 | as built: how a screen is opened by the tests that look at all screens is registered in one file per screen (#171) |
| 0.10.6 | 2026-12-16 | as built (#18): the arrows (one for each direction, at most 12, none for a size), the words in the hint bar, Lock position on a shape or an empty place, the rebuild time after the message of the status bar, and what the solver says of whole shapes |
| 0.10.5 | 2026-12-16 | as built (#172): the modes of the workspace say for themselves what the hint bar, the properties panel, the bars, Esc, the search and the menus show; the window asks them and names none |
| 0.10.3 | 2026-12-15 | as built (#170): the solver's files are solver.cpp, gcs_model.h/.cpp, gcs_rules.*; one place for the rules of a constraint type |
| 0.10.2 | 2026-12-15 | as built (#169): what works in the 3D view is a layer of it, asked in one fixed order |
| 0.10.1 | 2026-12-15 | audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8 |
| 0.8.0 | 2026-12-15 | as built (#13): the benchmark comparison is a Python build test, build.benchmarks; the timing test is skipped in sanitizer and unoptimised builds |
| 0.5.0 | 2026-12-14 | audit 1 (#146): hc_save and hc_open use the .hackcad file; R-APP-003 prose |
| 0.4.3 | 2026-12-14 | as built (#6): the names of the functions for drawing, picking and pictures |
| 0.4.2 | 2026-12-14 | as built (#5): functions for newer files, recovery data and the save state; as built (#5): a newer file is saved with its version kept, as R-APP-006 C5 says; no shape cache yet |
| 0.3.4 | 2026-12-14 | as built (#3): undo, redo, the schema version, and one schema file built into the core; as built (#3): snapshot of the current document, preview, and groups as one step |
| 0.3.3 | 2026-12-14 | as built (#4): hc_last_error and hc_free_mesh; as built (#4): the library contains Open CASCADE's viewer modules, HackCAD does not load them |
| 0.3.1 | 2026-12-14 | as built (#1): hc_app_name gives the shell the app's name |
| 0.3.0 | 2026-12-14 | The Genmitsu is out of scope until its controller exists (SRC-32) |
| 0.2.0 | 2026-12-14 | Page created |
