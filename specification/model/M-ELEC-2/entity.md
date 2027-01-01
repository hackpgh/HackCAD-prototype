---
id: M-ELEC-2
title: Board and breadboard layout
status: active
version: pending
rev: 4
page: ARCH.2
slot: entities
order: 19
level: entity
realizes: [F-ELEC-1, F-ELEC-2, F-ELEC-3, F-ELEC-4, F-ELEC-9]
hash: b85199929c62
refs: [M-ELEC-1, M-PART-1]
---

F1: id: string · key — for example board-1
F2: type: enum — breadboard-full, breadboard-half, breadboard-mini, perfboard, stripboard, buspattern or milled; a linked board is milled with a link, a measured one is to come
F3: outline: OutlineRef — of a milled board a rectangle with a corner radius around the board's centre, or the ID of a closed sketch; for others the standard size, or a linked outline
F4: layers: int — 1 or 2 copper layers; one is on the bottom; a board linked from KiCad keeps the number in its file
F5: placements: list<Placement> — part designator, rotation, and the hole of each pin on a proto board ("a18", "+3", "bottom-3"), or X and Y from the board's centre, the side and a typed height on a milled one
F6: traces: list<Trace> · optional — net, layer, width, points and locked flag; also vias with net, place, hole and ring
F7: wires: list<BoardWire> · optional — from hole to hole, with the holes it bends over, flat or flexible, colour and net
F8: bridges: list<HolePair> · optional — solder bridges on perfboard
F9: cuts: list<Hole> · optional — strip cuts on stripboard
F10: rules: map — the milling bit (kind, angle and tip or diameter, depth) and a typed width and clearance; the values in force are worked out from them and not kept
F11: link: map · optional — of a linked board: path, format (kicad_pcb or step), SHA-256 hash and major version of the file, the last loaded board (outline, holes, parts, traces, vias), what was not taken over, what the last reload changed, and the items that are gone
F12: size: map — columns and rows of a proto board, or width and height of a milled one
F13: netlist: string — the ID of the project's netlist
F14: thickness: number · optional — of a milled board in mm, 1.6 unless typed
F15: holes: list<Hole> · optional — mounting holes of a milled board: place and diameter
F16: keepOuts: list<Area> · optional — corners of areas without copper
F17: rails: map · optional — the net of each power rail of a proto board: + and - at the top, bottom+ and bottom-; a rail that is not listed has no net
R1: parts: → M-ELEC-1 (0..*) — what is placed on it
R2: body: → M-PART-1 (0..1) — its 3D form: a part with one step for the board and one for each component
R3: promotedFrom: → M-ELEC-2 (0..1) — the breadboard it was promoted from
I1: A layout MUST NOT store connections of its own beyond its copper, wires and bridges
I2: Copper or wire that joins two nets MUST be reported as an extra connection
I3: A linked board MUST NOT be edited
I4: On a breadboard, perfboard, stripboard or bus-pattern board every pin MUST sit on the 0.1 in grid
