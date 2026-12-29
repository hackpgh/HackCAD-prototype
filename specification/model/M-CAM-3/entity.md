---
id: M-CAM-3
title: Cutting tool
status: active
version: pending
rev: 1
page: ARCH.2
slot: entities
order: 17
level: entity
realizes: [F-CAM-3]
hash: b8eca56402a0
refs: [M-CAM-2]
---

F1: id: string · key — for example carbide3d-201; it is also the name of its file
F2: name: string — what the shop calls it
F3: type: enum — flat, ball, bull_nose, v_bit, tapered_ball, drill, countersink, surfacing or tap
F4: diameter: decimal — in the unit of the bit (inches or mm), as typed; converted without rounding
F5: geometry: map — cutting length, reach below the holder, shank, flutes, and the angle of the tip or the corner radius where the type has one
F6: flute: enum · optional — upcut, downcut, compression or straight
F7: cutting: map — per material: chip load, depth per pass and spindle speed, each only when a source gives it, and a note; feed and plunge are worked out
F8: inDrawer: bool — false for a bit that is known and not there; a bit of the starter set is never owned
F9: number: int — the tool number for G-code; kept by the job (M-CAM-2.F16), not by the library
F10: drawer: string · optional — where it is
F11: source: map — of a starter bit: where its sizes and its speeds come from, with the link and the day they were read
I1: Diameter and cutting length MUST be greater than zero
I3: A cutting length MUST NOT be greater than the reach, nor an angle outside 10 to 170 degrees
I2: Tool numbers MUST be unique within one job
