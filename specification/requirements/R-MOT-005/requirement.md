---
id: R-MOT-005
title: Drive this gear
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 5
source: [F-MOT-1.AC5, F-MOT-1.C7]
constrained_by: [A-MOT-1, A-LIB-1, A-EVAL-1]
design: [SCR-MOTION-02.E7]
requires: [R-MOT-004, R-MOT-002]
hash: 7c9a5e2352bc
pins: [specification@0.19.16]
---

C1: A-MOT-1 MUST place the chosen motor on the side of the host away from the gear, with its shaft on the gear's axis and through the host.
C2: A-MOT-1 MUST offer the other side.
C3: A-MOT-1 MUST set the gear's bore from the motor's shaft, with its flat where it has one, and the press fit of the printer profile.
C4: A-MOT-1 MUST cut a clearance hole for the motor's boss and one slot for each mounting hole, all along the line between the two gears' centres, with 1.5 mm of movement to each side by default.
C5: A-MOT-1 MUST add the motor, the bore, the holes and the drive in one undoable step.
C6: A-MOT-1 MUST refuse a motor that would hit another part, naming it, or whose shaft does not reach at least half of the gear's width, with the missing length.
C7: A-MOT-1 MUST keep the holes on the line between the centres when the gear is moved.
V1: Driving the pinion with a NEMA 17 gives four slots of ±1.5 mm that point at the large gear.
