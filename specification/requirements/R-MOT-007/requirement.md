---
id: R-MOT-007
title: Snap a motor to a rail end
status: active
version: pending
rev: 1
page: REQ.MOT
slot: reqs
order: 7
source: [F-MOT-1.C6, F-MOT-1.AC3]
constrained_by: [A-MOT-1, A-LIB-1]
design: [SCR-MOTION-02.E8]
requires: [R-ASM-006]
hash: 2e628e9f87b0
pins: [specification@0.21.4]
refs: [A-MOT-1]
---

C1: A-MOT-1 MUST offer the snap when a motor is put down within 20 px of the end of an extrusion or rail.
C2: A-MOT-1 MUST offer Belt side Front and Back, and place the shaft upright beside the rail's end on that side.
C3: A-MOT-1 MUST set the first offset so that the motor and its pulley are at least 2 mm clear of the rail and of any wheels on it.
C4: A-MOT-1 MUST show both offsets as dimensions that can be dragged or typed.
C5: A-MOT-1 MUST add the chosen pulley to the shaft, at a height where its belt is level with the idler if one exists.
C6: A-MOT-1 MUST keep the motor at its offset from the rail's end when the rail's length changes.
V1: With Belt side Back, the slider's motor stands at X -32, Y 64 relative to the rail's end.
