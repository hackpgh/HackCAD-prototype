---
id: R-MOT-002
title: Drive a joint with a motor
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 2
source: [F-MOT-1.C2]
constrained_by: [A-MOT-1]
design: [SCR-MOTION-02.E4, SCR-MOTION-02.A1]
requires: [R-MOT-001]
hash: 8857d7782345
---

C1: A-MOT-1 MUST let a motor, or any revolute or slider joint, be driven at a constant speed, taking the speed from the motor part where it states one.
C2: A-MOT-1 MUST refuse a speed that is not a finite number.
C3: A-MOT-1 MUST treat a negative speed as the other direction.
C4: A-MOT-1 MUST let the driven joint be moved to a typed value or with a handle, moving everything that is linked to it.
C5: A-MOT-1 MUST refuse a second drive on joints that are already linked to a driven one, naming the first drive.
C6: A-MOT-1 MUST report the joint value at which the mechanism cannot move further.
V1: The toaster's motor joint runs at 60 rpm without a typed number.
