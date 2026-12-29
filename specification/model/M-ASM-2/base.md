---
id: M-ASM-2
title: Joint
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 10
level: entity
realizes: [F-ASM-2, F-SKT-11]
hash: f57a464b0a19
---

F1: id: string · key — for example joint-4
F2: type: enum — fastened, revolute, slider, cylindrical, planar or ball
F3: frameA: ConnectorRef — connector, face or edge on the first instance
F4: frameB: ConnectorRef — the matching place on the second instance
F5: offset: Transform · optional — gap, flip or turn between the frames
F6: limits: map · optional — lowest and highest value per free movement, as expressions
F7: value: map — current position of each free movement
R1: instanceA: → M-ASM-1 (1) — the part that stays
R2: instanceB: → M-ASM-1 (1) — the part that moves
R3: interfaceSketch: → M-SKT-1 (0..1) — a shared shape one part adds and the other cuts, with a clearance per side
I1: The two frames MUST be on different instances
I2: The value of a movement MUST stay within its limits
<!-- file: prose.md -->
Says how two instances are connected and how they can still move. It joins a named frame on one instance to a named frame on the other (SRC-15#p17). Limits accept parameters, so a slider can run from 0 to `travel`.
