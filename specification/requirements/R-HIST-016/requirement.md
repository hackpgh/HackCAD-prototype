---
id: R-HIST-016
title: Show the finished part while its sketch is edited
status: active
version: 0.10.15
rev: 1
page: REQ.HIST
slot: reqs
order: 16
requires: [R-HIST-002, R-HIST-014]
source: [F-HIST-5.AC1, F-HIST-5.AC2, F-HIST-5.AC3, F-HIST-5.AC5]
constrained_by: [A-UI-1, A-EVAL-1, A-SOLV-1, A-REND-1]
design: [SCR-MODEL-04.E3, SCR-MODEL-04.E6, SCR-MODEL-04.S3, SCR-MODEL-04.S5, SCR-MODEL-04.I3]
hash: 4213ef21a4ce
pins: [specification@0.10.28]
refs: [A-REND-1, A-UI-1]
---

C1: A-UI-1 MUST show the finished part when a sketch that feeds later steps is opened, and offer the switch Result / At this step, with Result as the default each time.
C2: A-UI-1 MUST show the part as built just before the steps that use the sketch when At this step is chosen, without changing the rollback position.
C3: A-UI-1 MUST request a rebuild 150 ms after the last pointer movement of a drag, and at once when a value is typed or a drag ends.
C4: A-UI-1 MUST draw every solved position of the sketch during a drag without waiting for the rebuild.
C5: A-REND-1 MUST draw the outline of the faces that differ from the part at the opening of the sketch as dashed lines until the sketch is finished.
C6: A-UI-1 MUST keep the last good solid visible while a rebuild runs or a later step fails.
V1: A recorded drag shows the sketch at every frame and one rebuild per pause.
