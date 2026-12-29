---
id: M-CAM-2
title: Job, setup and operation
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 16
level: entity
realizes: [F-CAM-1, F-CAM-2, F-CAM-7, F-CAM-8]
hash: 520ce07cf90c
---

F1: id: string · key — for example job-1
F2: name: string — used in file names
F3: stockSize: Size — from a stock item, or the part plus a margin
F4: setups: list<Setup> — in order
F5: setup.side: enum — top or bottom, with the flip axis
F6: setup.zero: Point — the work zero on the stock
F7: setup.pins: list<Point> · optional — registration pins on the flip axis
F8: setup.operations: list<Operation> — in cutting order
F9: operation.type: enum — pocket, profile, drill, countersink, engrave, vcarve, facing, reliefrough, relieffinish or isolation
F10: operation.geometry: list<PersistentRef> — faces, edges, features, board layers or a height field
F11: operation.settings: map — depths, stepover, tabs, side, and any feed or speed the user changed
F12: heightField: map · optional — image, size, maximum depth, base thickness, polarity and smoothing
R1: machine: → M-CAM-1 (1) — where it runs
R2: stock: → M-STOCK-1 (0..1) — what is cut
R3: tools: → M-CAM-3 (0..*) — tools used by the operations
R4: part: → M-PART-1 (0..*) — what is made
R5: board: → M-ELEC-2 (0..1) — set for a board milling job; the job follows its edits
I1: An operation MUST belong to exactly one setup and use exactly one tool
I2: Both setups of a flipped job MUST use the same pin positions, mirrored over the flip axis
I3: An outline operation that frees the part MUST be the last cut of its setup
<!-- file: prose.md -->
The plan for cutting something. A job picks a machine and stock; each setup is one way the stock is held (side, zero, pins); each operation is one tool doing one thing (SRC-15#p57). Toolpaths are computed and not stored. The geometry can be model features, the layers of a board, or a height field made from a depth map.
