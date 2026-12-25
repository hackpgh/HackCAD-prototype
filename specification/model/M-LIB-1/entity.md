---
id: M-LIB-1
title: Library component
status: active
version: pending
rev: 2
page: ARCH.2
slot: entities
order: 8
level: entity
realizes: [F-LIB-1, F-LIB-2, F-LIB-3]
hash: 1c7d84214c8a
refs: [M-PART-1]
---

F1: id: string · key — stable across library versions
F2: version: string — changes when dimensions change
F3: shelf: string — the ID of a shelf of the catalogue, such as hardware or motion
F4: origin: enum — builtin, space, user, or project for the copy a project keeps
F5: exposed: list<string> — parameters a user may set; the rest are locked
F6: sizes: list<Row> · optional — named sizes such as M3 × 8, each a formula for some of the open settings
F7: connectors: list<Connector> — named frames of kind axis or seat, each with a point and a direction in the part's frame
F8: footprint: list<Cut> · optional — cylinders and cones, in formulas of the settings, cut into the host
F9: metadata: map — dimension source, standard, tags, BOM name, supplier part, owner, licence, and whether it is bought
F10: electrical: map · optional — pins with their roles, and ratings
F11: format: integer — the file format, 1; a newer one is refused
F12: name: string — what the rail shows
F13: machine: map · optional — of a machine, which is inserted as a Reference only: its travel box from the smallest to the largest position of each axis, and its feet, in the part's frame
R1: part: → M-PART-1 (1) — the parametric part itself
I1: A template MUST hold data only
I2: Metadata MUST name where the dimensions come from
