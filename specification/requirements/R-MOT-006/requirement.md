---
id: R-MOT-006
title: Belt drive with real lengths
status: active
version: pending
rev: 1
page: REQ.MOT
slot: reqs
order: 6
source: [F-MOT-1.AC3, F-MOT-1.C5]
constrained_by: [A-MOT-1, A-LIB-1, A-ASM-1]
design: [DLG-MOTION-02.E1, DLG-MOTION-02.E2, DLG-MOTION-02.E3, DLG-MOTION-02.E4, DLG-MOTION-02.E5, DLG-MOTION-02.E6, DLG-MOTION-02.E7, DLG-MOTION-02.E8, DLG-MOTION-02.S1, DLG-MOTION-02.S2, DLG-MOTION-02.S3, SCR-MOTION-02.E9]
requires: [R-MOT-001]
hash: ca8d3fa4308f
pins: [specification@0.21.4]
refs: [A-ASM-1, A-MOT-1]
---

C1: A-MOT-1 MUST work out the loop length from the pulleys' pitch diameters (teeth x pitch / pi) and positions as straight parts plus arcs, within 0.1 mm, for two or more pulleys.
C2: A-MOT-1 MUST, for an open belt, add 5% for clamping and round up to the next 50 mm for the length to buy.
C3: A-MOT-1 MUST, for a closed loop, choose the nearest stock length from the library and say how far, and which way, to move the idler.
C4: A-MOT-1 MUST refuse a closed loop that needs a longer move than the idler's slot, which the member states, allows.
C5: A-MOT-1 MUST, for an open belt, add a belt clamp to the driven part, and the link from the motor to its slider, in the same undoable step.
C6: A-MOT-1 MUST report pulleys that are not in one plane within 0.5 mm or not parallel within 0.5 degrees, with the offset.
C7: A-MOT-1 MUST report parts that the belt passes through.
C8: A-MOT-1 MUST warn when fewer than 6 teeth of the motor pulley, or of a pulley that turns a shaft, are in contact.
C9: A-MOT-1 MUST work out everything again when the pulleys move or their teeth change.
C10: A-ASM-1 MUST list the belt on the BOM with the length to buy.
V1: The camera slider gives 40 mm per turn, a 1,370 mm loop, 1,450 mm to buy and 80 steps per mm.
