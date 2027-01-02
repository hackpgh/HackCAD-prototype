---
id: R-MOT-008
title: Motion study with plot and scrubber
status: active
version: pending
rev: 1
page: REQ.MOT
slot: reqs
order: 8
source: [F-MOT-2.AC2, F-MOT-2.AC3, F-MOT-2.C1, F-MOT-2.C2, F-MOT-2.C3, F-MOT-2.C6]
constrained_by: [A-MOT-1, A-ASM-1, A-REND-1]
design: [SCR-MOTION-01.E1, SCR-MOTION-01.E2, SCR-MOTION-01.E3, SCR-MOTION-01.E4, SCR-MOTION-01.E7, SCR-MOTION-01.E8, SCR-MOTION-01.S1, SCR-MOTION-01.S4, SCR-MOTION-01.S5, SCR-MOTION-01.A1, SCR-MOTION-01.A2, UXR-MOTION-002.C1, UXR-MOTION-002.C2]
requires: [R-MOT-002]
hash: b4845c9f18cd
pins: [specification@0.21.4]
refs: [A-MOT-1, A-UI-1]
---

C1: A-MOT-1 MUST run One turn of motor as one full turn of the driven joint at its speed, solved at steps of at most 2 degrees and at most 0.1 s.
C2: A-MOT-1 MUST plot any joint's value with its lowest, highest and range, in degrees or in the project's length unit.
C3: A-UI-1 MUST move the model to the scrubber's moment within 33 ms, and the plot's cursor with it, in both directions.
C4: A-MOT-1 MUST store studies with the project as what was asked, without their results.
C5: A-MOT-1 MUST mark a result out of date when a parameter, a joint or a part that it depends on changes.
C6: A-MOT-1 MUST run the study again on request.
C7: A-MOT-1 MUST show the curve of the last run that differs in a dashed line beside the new one, until the project is closed.
C8: A-MOT-1 MUST stop at the last valid position and report the joint value when the mechanism cannot go on.
C9: A-MOT-1 MUST NOT draw a curve past that position.
C10: A-MOT-1 MUST let free joints be dragged outside a study with all linked parts following.
C11: A-UI-1 MUST tell several curves apart by line style and a label as well as colour.
C12: A-UI-1 MUST play in steps when the system asks for reduced motion.
V1: The flap reads 43 degrees with an 18 mm rocker and 51 degrees with 15 mm.
