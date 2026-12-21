---
id: R-MOT-014
title: Cam, bevel and worm generators
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 14
source: [F-MOT-3.AC6, F-MOT-3.C5]
constrained_by: [A-MOT-1, A-KERN-1]
design: [DLG-MOTION-01.E9]
requires: [R-MOT-004]
hash: 393f605be4dc
pins: [specification@0.20.9]
---

C1: A-MOT-1 MUST make a plate cam from its base radius, lift, and rise, dwell and fall angles, with a smooth rise and fall (cycloidal), and a follower on a slider.
C2: A-MOT-1 MUST refuse a cam whose angles do not add up to 360 degrees, or whose shape would undercut its follower's roller, naming the place.
C3: A-MOT-1 MUST make a bevel pair at 90 degrees from a ratio and a tooth size, with the tips of both cones meeting.
C4: A-MOT-1 MUST make a worm pair from the ratio and the worm's starts, with the ratio equal to wheel teeth / starts.
C5: A-MOT-1 MUST mark a worm pair as one that the wheel cannot drive when the worm's lead angle is below 5 degrees.
C6: A-MOT-1 MUST NOT let the wheel of such a pair be dragged.
C7: A-MOT-1 MUST create the joints and the link of each generator in the same undoable step, and apply the mesh check to bevel and worm pairs.
V1: Each pair turns at its ratio, and the follower rises by exactly the lift.
