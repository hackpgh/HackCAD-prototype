---
id: M-LIB-1
title: Library component
status: active
version: pending
rev: 7
page: ARCH.2
slot: entities
order: 8
level: entity
realizes: [F-LIB-1, F-LIB-2, F-LIB-3]
hash: 1db79e3034e7
refs: [M-PART-1, R-ASM-007, R-LIB-018]
---

F1: id: string · key — stable across library versions
F2: version: string — changes when dimensions change
F3: shelf: string — the ID of a shelf of the catalogue, such as hardware or motion
F4: origin: enum — builtin, space, user, or project for the copy a project keeps
F5: exposed: list<string> — parameters a user may set; the rest are locked
F6: sizes: list<Row> · optional — named sizes such as M3 × 8, each a formula for some of the open settings; a part that comes in one size has none
F7: connectors: list<Connector> — named frames of kind axis or seat, each with a point and a direction in the part's frame; the point is numbers, or formulas of the settings for one that moves with a length, except for a seat
F8: footprint: list<Cut> · optional — cylinders, cones and rounded recesses (width, length, corner radius), in formulas of the settings, cut into the host, each once or as many times as a setting says, one step after the other
F9: metadata: map — dimension source, standard, tags, BOM name, supplier part, owner, licence, whether it is bought, its process: print or cut, and the screw of a router base
F10: electronic: map · optional — of a part of a circuit: its designator's letters, pins with number, name and role, ratings, pads with their size, shape and hole, the outline and marks of its silkscreen, holes without copper, height above the board, ports (openings with a place, direction and size), the edge that a connector puts on the board's outline, and whether it runs warm; in mm, in the part's frame, seen from above. Not the footprint of F8, which cuts a host
F11: format: integer — the file format, 1; a newer one is refused
F12: name: string — what the rail shows
F13: machine: map · optional — of a machine, which is inserted as a Reference only: its travel box from the smallest to the largest position of each axis, and its feet, in the part's frame
F14: counts: map · optional — settings that are worked out as whole numbers: how many fit on a length, one every so far, and at least one
F15: top: enum · optional — below, for a part whose working side points down in its own frame, such as a motor with its shaft; the shape from the top (R-LIB-018) is then seen from below
F16: mount: map · optional — what holds the part on a host: the name of the step, the bodies that it adds and what is cut from these again, in formulas of the settings (R-ASM-007); the holes in the host come from the footprint
R1: part: → M-PART-1 (1) — the parametric part itself
I1: A template MUST hold data only
I2: Metadata MUST name where the dimensions come from
