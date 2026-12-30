---
id: R-MOT-002
title: Drive a joint with a motor
status: active
version: pending
rev: 1
page: REQ.MOT
slot: reqs
order: 2
source: [F-MOT-1.C2]
constrained_by: [A-MOT-1]
design: [SCR-MOTION-02.E4, SCR-MOTION-02.A1]
requires: [R-MOT-001]
hash: 3e4882782be2
refs: [A-MOT-1]
---

C1: A-MOT-1 MUST let a motor, or any revolute, slider or cylindrical joint, be driven at a constant speed: the typed one, else the one that the motor part states, else 60 rpm or 10 mm/s.
C2: A-MOT-1 MUST refuse a speed that is not a finite number.
C3: A-MOT-1 MUST treat a negative speed as the other direction.
C4: A-MOT-1 MUST let the driven joint be moved to a typed value or with a handle, moving everything that is linked to it.
C5: A-MOT-1 MUST refuse a second drive on joints that are already linked to a driven one, naming the first drive.
C6: A-MOT-1 MUST report the joint value at which the mechanism cannot move further.
C7: A-MOT-1 MUST run a driven joint until the member stops it or the mechanism cannot move further.
C8: A-MOT-1 MUST keep a whole run as one step of Undo.
C9: A-MOT-1 MUST place the parts of a run by the time that has passed alone, so that the same steps of time give the same positions.
V1: The toaster's motor joint runs at 60 rpm without a typed number.
