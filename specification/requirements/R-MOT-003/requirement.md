---
id: R-MOT-003
title: Gear pair from a ratio and a tooth size
status: active
version: pending
rev: 1
page: REQ.MOT
slot: reqs
order: 3
source: [F-MOT-1.AC1, F-MOT-1.AC4, F-MOT-1.C3]
constrained_by: [A-MOT-1, A-PROF-1]
design: [DLG-MOTION-01.E1, DLG-MOTION-01.E2, DLG-MOTION-01.E3, DLG-MOTION-01.E4, DLG-MOTION-01.E5, DLG-MOTION-01.E6, DLG-MOTION-01.E7, DLG-MOTION-01.S1, DLG-MOTION-01.S2, DLG-MOTION-01.I2, UXR-MOTION-001.C2]
requires: [R-MOT-001]
hash: a0833a733391
pins: [specification@0.21.4]
refs: [A-MOT-1, A-UI-1]
---

C1: A-MOT-1 MUST use module 0.8 for Fine, 1.0 for Medium and 1.5 for Coarse, with a pressure angle of 20 degrees.
C2: A-MOT-1 MUST take the backlash from the printer profile's running clearance.
C3: A-MOT-1 MUST, when the distance is free, use the smallest pinion of 20 teeth or more that gives a whole number of teeth for the large gear, and when no pinion of up to 60 teeth does, the smallest one whose ratio is within 0.005 of it or else the nearest, and say both ratios.
C4: A-MOT-1 MUST set the distance between centres to module x (teeth 1 + teeth 2) / 2.
C5: A-MOT-1 MUST, when the distance is fixed by two shafts, use the tooth counts that meet both the distance and the ratio, and otherwise offer the two nearest ratios at this tooth size and every other tooth size that fits, without changing anything by itself.
C6: A-MOT-1 MUST refuse a gear with fewer than 12 or more than 200 teeth, and a ratio that is not between 1 : 1 and 10 : 1 for one pair.
C7: A-MOT-1 MUST let module, pressure angle (14.5 to 25 degrees), backlash and tooth counts be changed under More.
C8: A-MOT-1 MUST keep both gears at the same module and pressure angle.
C9: A-UI-1 MUST keep the distance between centres fixed while the pinion is dragged around the large gear with the gear panel open.
V1: 3 : 1 at Medium gives 20 and 60 teeth, 40 mm apart.
