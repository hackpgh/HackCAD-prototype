---
id: A-ELEC-1
title: Netlist and board model
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 20
level: component
realizes: [F-ELEC-1, F-ELEC-2, F-ELEC-3, F-ELEC-5, F-ELEC-6, F-ELEC-7, F-ELEC-8, F-ELEC-9, F-CAM-8]
hash: fbb407bb8f81
---

P1: provides: project netlist — nets, pins and part ratings, with a JSON export for other tools
P2: provides: boards and proto boards — placement, traces, vias, wires, bridges, strip cuts and jumpers, with connectivity of every hole
P3: provides: view differences — connections still to make and connections the netlist does not have
P4: provides: design check — clearance, width, shorts, unconnected pins, part safety rules, with a fix for each
P5: provides: KiCad link — outline, holes, component bodies and connectors, reloaded when the file changes
P6: provides: board to 3D and enclosure features — standoffs, port cutouts and lid, for drawn, linked and measured boards
P7: provides: wiring list, pin map, build sheet and machine configuration export
P8: provides: copper, drill and outline layers for milling
U1: uses A-DOC-1 — electronics commands
U2: uses A-EVAL-1 — registers board and enclosure feature types
U3: uses A-LIB-1 — electronic parts, footprints and proto board hole maps
U4: uses A-PROF-1 — milling bit limits that set trace width and clearance
U5: uses A-ASM-1 — part positioning constraints and case openings
U6: uses A-MOT-1 — steps per mm, steps per degree and travel limits for the machine configuration
U7: uses A-DRW-1 — 1:1 build sheet and schematic graphics
U8: uses A-XCH-1 — STEP import when a KiCad file cannot be read
K1: A project MUST have exactly one netlist, and every view MUST read and change connections only through it
K2: A view MUST NOT be rewired silently; a difference is shown as an airwire or an extra-connection marker
K3: A linked KiCad board MUST NOT be edited or written to; only a copy can be edited
K4: A KiCad reload MUST keep the identity of holes and connectors that still exist
K5: Boards MUST have one or two copper layers
<!-- file: prose.md -->
The electronics module. One project has one netlist: the list of which pins are connected. Boards, breadboards and the schematic are views that each hold only placement and copper or wires; a connection changed in one view is changed in the netlist, and the other views show the difference as an airwire still to make or an extra connection to remove (SRC-15#p45).

A board can be drawn here (one or two layers), built on a breadboard, perfboard, stripboard or bus-pattern board, or linked from KiCad as a read-only reference that reloads when its file changes. A linked board is found by path and content hash, and its holes and connectors keep their names over a reload so that joints survive (SRC-15#p45). Either way the result is a part with component bodies, so enclosures work the same for all of them.

The module also derives wiring lists, pin maps, build sheets and machine configuration files, and runs the design check: clearance, width, unconnected pins and safety rules such as an E-stop wired only to a pin.
