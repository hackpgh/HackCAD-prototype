---
id: M-ASM-2
title: Joint
status: active
version: pending
rev: 1
page: ARCH.2
slot: entities
order: 10
level: entity
realizes: [F-ASM-2, F-SKT-11]
hash: 507ff76346e0
refs: [M-ASM-1, M-SKT-1]
---

F1: id: string · key — for example mate-4; the joints of woodwork have the IDs joint-n
F2: type: enum — fastened, revolute, slider, cylindrical, planar or ball
F3: still: End — the part that stays: the way to it through the sub-assemblies, what was picked on it (the whole part, a face, an edge or a corner, by its lasting name), whether that is a line, a flat face or a point, and its frame in the axes of the source part
F4: moving: End — the same for the part that moves
F5: offset: Transform — where the frame of the moving end is in that of the other with all values at 0: as the parts stood when they were joined, or brought together, or turned round
F6: limits: map · optional — lowest and highest value per free movement (travel, turn, x, y, tilt_x, tilt_y), each a number or a formula with its last value
F7: values: map — current position of each free movement, in mm or degrees
F8: automatic: bool — made by HackCAD because two parts touch
R1: still: → M-ASM-1 (1) — the part that stays
R2: moving: → M-ASM-1 (1) — the part that moves
R3: interfaceSketch: → M-SKT-1 (0..1) — a shared shape one part adds and the other cuts, with a clearance per side; not built yet
R4: parent: → M-ASM-1 (0..1) — the sub-assembly it belongs to; none for the assembly of the project
I1: The two frames MUST be on different instances
I2: The value of a movement MUST stay within its limits
