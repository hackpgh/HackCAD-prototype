---
id: R-MOT-013
title: Mirror a mechanism
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 13
source: [F-MOT-3.AC5, F-MOT-3.C4]
constrained_by: [A-MOT-1, A-ASM-1]
design: [DLG-MOTION-05.E1, DLG-MOTION-05.E2, DLG-MOTION-05.E3, DLG-MOTION-05.S1, UXR-MOTION-001.C1]
requires: [R-MOT-002, R-ASM-004]
hash: 4467c9f5f4a6
pins: [specification@0.21.4]
---

C1: A-MOT-1 MUST mirror every body, joint, limit, link and drive of the selected mechanism about the chosen plane, in one undoable step.
C2: A-MOT-1 MUST keep the copy linked, so that a change to the first side changes the second.
C3: A-MOT-1 MUST, with Shared input on, which is the default, join the copied crank to the same driven shaft and make no second motor.
C4: A-MOT-1 MUST turn Shared input off with a reason when the shaft does not reach the mirrored crank, and then make a drive of its own that runs in step.
C5: A-MOT-1 MUST turn the direction of movement so that both sides move as mirror images.
C6: A-MOT-1 MUST warn when a selected mechanism has a joint to a part that is not selected and not on the mirror plane, naming the joint.
V1: Both wings go up together on one motor.
