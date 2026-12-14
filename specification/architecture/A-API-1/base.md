---
id: A-API-1
title: C interface
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 1
level: component
realizes: [F-APP-1, F-APP-2]
hash: 0fffdfa7090f
---

P1: provides: document lifecycle — `hc_create`, `hc_destroy`, `hc_new`, `hc_open`, `hc_save`, `hc_close`
P2: provides: `hc_execute` — runs one schema-valid command (JSON) and returns a status and the new document revision
P3: provides: `hc_poll_events` — returns the events queued since the last call, in order, each with its document revision
P4: provides: `hc_fetch_mesh` — triangles, normals, face names and edge polylines of one body at a given revision and quality
P5: provides: `hc_query` — read-only views as JSON: model tree, history, parameters, constraints, warnings, tables and toolpaths
P6: provides: `hc_export` and `hc_import` — run an exporter or importer and return bytes or a list of problems
P7: provides: the command, event and query schema, with its version number, as JSON Schema files in the code repository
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
K1: Every function MUST have C linkage and use only C types; no C++ type, Qt type or kernel type crosses the interface
K2: A C++ exception MUST NOT cross the interface; a failure is returned as a status code with a plain-language message
K3: The interface MUST NOT expose B-rep shapes or kernel handles; shells receive only meshes, polylines and JSON
K4: Every command, event and query MUST validate against the published schema, and the schema version MUST change when a message changes shape
K5: `hc_execute` MUST NOT block on a geometry rebuild; the result is announced by an event
K6: All functions for one context MUST be called from one thread; the core does its own threading behind them
<!-- file: prose.md -->
The only door into the core. Every shell (the Qt app now, the iPad slices and the web version after 1.0) calls the same C functions in the same process: commands go in, events and meshes come out, all described by one versioned schema (SRC-15#p42-43, SRC-17#p7). Shells never see a B-rep shape, so a shell can be replaced without touching geometry code.

The functions are declared in one header, `hackcad/hc_api.h`, and start with `hc_`. Commands, events and queries are UTF-8 JSON validated against the schema files that live beside the header in the code repository; meshes are plain binary arrays, because they are large. Lengths cross the interface in millimetres and angles in degrees (assumed: the sources do not fix the interface units); a value the user typed also travels as its original expression, such as `3 in + 5 mm`.

Commands that only change intent return at once. Geometry is computed on the core's worker threads and announced later by events, so a shell polls events from its own loop and never waits inside a call. The contract tests call these functions directly and check every command and event against the schema (SRC-15#p59).
