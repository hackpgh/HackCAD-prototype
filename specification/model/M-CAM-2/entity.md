---
id: M-CAM-2
title: Job, setup and operation
status: active
version: pending
rev: 2
page: ARCH.2
slot: entities
order: 16
level: entity
realizes: [F-CAM-1, F-CAM-2, F-CAM-7, F-CAM-8]
hash: 64bfd58ee1ea
refs: [M-CAM-1, M-CAM-3, M-ELEC-2, M-PART-1, M-STOCK-1]
---

F1: id: string · key — for example job-1
F2: name: string — used in file names
F3: blank: map — its kind and what the kind needs: a margin around the part; an item of the stock library with the length and width of the piece; or a body. Its size is worked out
F4: setups: list<Setup> — in order
F5: setup.flip: enum — none, x or y: about which axis the blank is turned over; the side that is up follows from it
F6: zero: map — the work zero of the job: top or bottom with one of nine places, or a picked point on the surface of the stock
F7: setup.pins: list<Pin> — registration pins with position and diameter; empty when there are none
F8: setup.operations: list<Operation> — in cutting order
F9: operation.type: enum — face, pocket, contour, drill, peck_drill, spot, bore, tap, countersink, engrave, v_carve, relief_rough, relief_finish, isolation or outline
F10: operation.geometry: list<PersistentRef> — faces and edges of the body that is cut; board layers and a height field come with their operations
F11: operation.settings: map — depths, stepover, tabs, side, the preset (gentle, normal or fast), and any feed, speed or depth per pass the user changed
F13: operation.on: bool — an operation that is off stays in the list and is not cut
F14: operation.tool: string · optional — empty while no bit is chosen
F15: material: enum · optional — what is cut, as the bits name it; empty to go by the stock
F16: tools: list<map> — each bit that the operations use, once, with its number and a copy of its data; numbers stay until somebody asks for new ones
F17: operation.need: map — what the cut asks of its bit: the narrowest place, an inside corner, a hole, a screw head with its angle, or a line width
F12: heightField: map · optional — image, size, maximum depth, base thickness, polarity and smoothing
R1: machine: → M-CAM-1 (1) — where it runs, by ID, with the name kept beside it for a computer without that machine
R2: stock: → M-STOCK-1 (0..1) — what is cut
R3: tools: → M-CAM-3 (0..*) — tools used by the operations
R4: body: → M-PART-1 (1) — the body that is cut
R5: board: → M-ELEC-2 (0..1) — set for a board milling job; the job follows its edits
I1: An operation MUST belong to exactly one setup and use at most one tool; one without a tool is not cut
I2: Both setups of a flipped job MUST use the same pin positions, mirrored over the flip axis
I3: An outline operation that frees the part MUST be the last cut of its setup
