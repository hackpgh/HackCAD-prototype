---
id: A-ELEC-1
title: Netlist and board model
status: active
version: pending
rev: 1
page: ARCH.1
slot: elements
order: 20
level: component
realizes: [F-ELEC-1, F-ELEC-2, F-ELEC-3, F-ELEC-5, F-ELEC-6, F-ELEC-7, F-ELEC-8, F-ELEC-9, F-CAM-8]
hash: b3dbbee7abcd
refs: [A-ASM-1, A-DOC-1, A-DRW-1, A-EVAL-1, A-LIB-1, A-MOT-1, A-PROF-1, A-XCH-1]
---

P1: provides: project netlist — nets, pins and part ratings, with a JSON export for other tools
P2: provides: boards and proto boards — placement, traces, vias, wires, bridges, strip cuts and jumpers, with connectivity of every hole
P3: provides: view differences — connections still to make and connections the netlist does not have
P4: provides: design check — clearance, width, shorts, unconnected pins, part safety rules, with a fix for each
P5: provides: KiCad link — outline, holes, component bodies and connectors, reloaded when the file changes
P9: provides: the common form of a board — outline, thickness, holes, and components with place, height, ports and warmth, from which its solid and later its enclosure are made
P6: provides: board to 3D and enclosure features — standoffs, port cutouts and lid, for drawn, linked and measured boards
P7: provides: wiring list, pin map, build sheet and machine configuration export
P8: provides: copper, drill and outline layers for milling
U1: uses A-DOC-1 — electronics commands
U2: uses A-EVAL-1 — registers board and enclosure feature types
U3: uses A-LIB-1 — electronic parts, footprints and proto board hole maps
U4: uses A-PROF-1 — milling bit limits that set trace width and clearance; until the machine's bits are kept, the bit is typed at the board
U5: uses A-ASM-1 — part positioning constraints and case openings
U6: uses A-MOT-1 — steps per mm, steps per degree and travel limits for the machine configuration
U7: uses A-DRW-1 — 1:1 build sheet and schematic graphics
U8: uses A-XCH-1 — STEP import when a KiCad file cannot be read
K1: A project MUST have exactly one netlist, and every view MUST read and change connections only through it
K2: A view MUST NOT be rewired silently; a difference is shown as an airwire or an extra-connection marker
K3: A linked KiCad board MUST NOT be edited or written to; only a copy can be edited
K4: A KiCad reload MUST keep the identity of holes and connectors that still exist
K5: Boards MUST have one or two copper layers
