---
id: M-ELEC-2
title: Board and breadboard layout
status: active
version: 0.21.1
rev: 1
page: ARCH.2
slot: entities
order: 19
level: entity
realizes: [F-ELEC-1, F-ELEC-2, F-ELEC-3, F-ELEC-4, F-ELEC-9]
hash: d163238a73eb
refs: [M-ELEC-1, M-PART-1]
---

F1: id: string · key — for example board-1
F2: type: enum — breadboard-full, breadboard-half, breadboard-mini, perfboard, stripboard, buspattern or milled; linked and measured boards are to come
F3: outline: OutlineRef — sketch, standard size or linked outline
F4: layers: int — 1 or 2 copper layers
F5: placements: list<Placement> — part designator, the hole of each pin and rotation
F6: traces: list<Trace> · optional — net, layer, width, points and locked flag; also vias and pads
F7: wires: list<BoardWire> · optional — from hole to hole, with the holes it bends over, flat or flexible, colour and net
F8: bridges: list<HolePair> · optional — solder bridges on perfboard
F9: cuts: list<Hole> · optional — strip cuts on stripboard
F10: rules: map — width and clearance, taken from the milling bit and depth
F11: file: string · optional — linked file entry, for a KiCad board
F12: size: map — columns and rows of a proto board, or width and height of a milled one
F13: netlist: string — the ID of the project's netlist
R1: parts: → M-ELEC-1 (0..*) — what is placed on it
R2: body: → M-PART-1 (0..1) — its 3D form with component bodies
R3: promotedFrom: → M-ELEC-2 (0..1) — the breadboard it was promoted from
I1: A layout MUST NOT store connections of its own beyond its copper, wires and bridges
I2: Copper or wire that joins two nets MUST be reported as an extra connection
I3: A linked board MUST NOT be edited
I4: On a breadboard, perfboard or stripboard every pin MUST sit on the 0.1 in grid
