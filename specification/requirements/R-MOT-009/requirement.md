---
id: R-MOT-009
title: Collisions and tight clearances during motion
status: active
version: pending
rev: 1
page: REQ.MOT
slot: reqs
order: 9
source: [F-MOT-2.AC1, F-MOT-2.AC4, F-MOT-2.C5]
constrained_by: [A-MOT-1, A-ASM-1]
design: [SCR-MOTION-01.E5, SCR-MOTION-01.E6, SCR-MOTION-01.S2, SCR-MOTION-01.S3, SCR-MOTION-01.I2]
requires: [R-MOT-008, R-ASM-009]
hash: 9d9afa41bdbc
pins: [specification@0.21.4]
refs: [A-MOT-1]
---

C1: A-MOT-1 MUST check for collisions at least every 0.1 s of the study and at least every 2 mm of movement of any part.
C2: A-MOT-1 MUST narrow the first contact down to 0.1 mm or 0.1 degrees.
C3: A-MOT-1 MUST stop playback at the first contact and report both parts, the time and the joint values.
C4: A-MOT-1 MUST include reference bodies unless the member turns them off.
C5: A-MOT-1 MUST leave out pairs that a joint connects, that gears, a rack or a lead screw let work on each other, or that an intended fit holds in contact, and say that parts connected by a joint are not compared.
C6: A-MOT-1 MUST report each pair of parts that are not joined and come closer than 20 mm at the end of a joint's travel, or closer than 1 mm at any time, with the distance and the moment.
C7: A-MOT-1 MUST check all of the study's time even after the first contact when the member asks for the complete list.
C8: A-MOT-1 MUST report "not checked", and not "no collisions", when the check was cancelled or failed, or for a part that could not be checked.
C9: A-MOT-1 MUST list a pair that shares volume before anything moves, and say that it is not followed.
V1: The slider reports no collisions, and the camera 12 mm from the idler end at full travel.
