---
id: R-HIST-011
title: Draw a picture of every step
status: active
version: 0.10.38
rev: 1
page: REQ.HIST
slot: reqs
order: 11
requires: [R-HIST-002, R-HIST-004]
source: [F-HIST-3.AC1, F-HIST-3.AC2, F-HIST-3.AC5]
constrained_by: [A-REND-1, A-EVAL-1, A-NAME-1, A-UI-1]
design: [SCR-MODEL-02.E2, SCR-MODEL-02.E7, SCR-MODEL-02.S3, SCR-MODEL-02.S4, SCR-MODEL-02.S7, UXR-MODEL-003.C1, UXR-MODEL-003.C3]
hash: db3e63119a47
pins: [specification@0.10.28]
refs: [A-REND-1, A-UI-1]
---

C1: A-REND-1 MUST draw each step off-screen at 160 × 110 px (times the display scale), from the front-right-top 3/4 direction, using the cached shape of that step.
C2: A-REND-1 MUST fit the camera to the bounding box of the finished part and use that camera for every step of the part.
C3: A-REND-1 MUST fill in orange the faces that the step made or changed in extent, and draw the others in the neutral part colour.
C4: A-REND-1 MUST key each picture by the hash of its step, the camera and the theme, and draw it again only when the key changes.
C5: A-REND-1 MUST draw pictures only when no preview or rebuild job is running, starting with the steps visible in the bar.
C6: A-UI-1 MUST show the old picture with a spinner until the new one is ready.
C7: A-UI-1 MUST show a failed step with a red frame, a warning triangle and a cross, and steps that are not built in grey with a dashed frame.
C8: A-UI-1 MUST show or hide the pictures by the "Show pictures" / "Hide pictures" button at the end of the bar, which is a setting of the member that follows guided mode until it is chosen, and, when they are hidden, show name and value only.
V1: The number of pictures drawn after an edit equals the number of changed steps.
