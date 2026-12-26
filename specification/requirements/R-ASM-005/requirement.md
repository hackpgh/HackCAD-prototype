---
id: R-ASM-005
title: Joint limits and dragging
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 5
source: [F-ASM-2.AC1, F-ASM-2.AC3, F-ASM-2.C3]
constrained_by: [A-ASM-1, A-PRM-1]
design: [DLG-ASM-01.E4, DLG-ASM-01.E5, SCR-ASM-01.I2, SCR-ASM-01.A2]
requires: [R-ASM-004]
hash: 2b4665755b74
pins: [specification@0.21.1]
---

C1: A-ASM-1 MUST accept a lowest and a highest limit for every free movement as a value with a unit, an expression, or a value of one of the joined parts such as slide.travel.
C2: A-ASM-1 MUST stop a dragged part at its limits within 0.001 mm or 0.001 degrees.
C3: A-ASM-1 MUST NOT let a part spring past a limit when the pointer moves fast.
C4: A-ASM-1 MUST follow a changed parameter.
C5: A-ASM-1 MUST move a part that is now outside its limits to the nearest limit and say so.
C6: A-ASM-1 MUST refuse a lowest limit above the highest, and keep the earlier values.
C7: A-ASM-1 MUST copy type and limits to other selected parts of the same source through Same as first, with each part's own faces.
C8: A-ASM-1 MUST move only what the joints allow when a part is dragged, taking along the parts fixed to it.
V1: The carriage stops at 0 and 500, and at 700 after travel becomes 700.
