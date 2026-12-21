---
id: R-MOT-004
title: Gear geometry, joints made with it, and mesh check
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 4
source: [F-MOT-1.AC1, F-MOT-1.AC2, F-MOT-1.C4]
constrained_by: [A-MOT-1, A-KERN-1, A-ASM-1]
design: [DLG-MOTION-01.E8, SCR-MOTION-02.E6, UXR-MOTION-001.C1, UXR-MOTION-001.V1]
requires: [R-MOT-003]
hash: f260336cc981
pins: [specification@0.20.9]
---

C1: A-MOT-1 MUST make involute spur gears with an outer diameter of module x (teeth + 2) and a root clearance of 0.25 x module, with flanks within 0.01 mm of the true curve.
C2: A-MOT-1 MUST thin the teeth by the backlash, shared equally between both gears.
C3: A-MOT-1 MUST add both bodies, both revolute joints and the gear link in one undoable step.
C4: A-MOT-1 MUST turn the second gear so that its teeth lie in the gaps of the first.
C5: A-MOT-1 MUST check the mesh over one full turn of the larger gear in steps of at most 1/20 of a tooth, and report the angle and depth of the first overlap over 0.01 mm, and any position without contact within the backlash + 0.05 mm.
C6: A-MOT-1 MUST mark an earlier mesh check as out of date when a gear, its bore or the distance changes.
V1: The pan gears turn without a collision in a full turn, and turning the pinion by 45 degrees turns the table by 15.
