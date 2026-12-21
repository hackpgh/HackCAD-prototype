---
id: R-HIST-011
title: Draw a picture of every step
status: active
version: 0.16.0
rev: 3
page: REQ.HIST
slot: reqs
order: 11
requires: [R-HIST-002, R-HIST-004]
source: [F-HIST-3.AC1, F-HIST-3.AC2, F-HIST-3.AC5]
constrained_by: [A-REND-1, A-EVAL-1, A-NAME-1, A-UI-1]
design: [SCR-MODEL-02.E2, SCR-MODEL-02.E7, SCR-MODEL-02.S3, SCR-MODEL-02.S4, SCR-MODEL-02.S7, UXR-MODEL-003.C1, UXR-MODEL-003.C3]
hash: ac76ce7e577d
pins: [specification@0.19.16]
refs: [A-REND-1, A-UI-1]
---

C1: A-REND-1 MUST draw each step off-screen at 160 × 110 px (times the display scale), from the front-right-top 3/4 direction, using the cached shape of that step.
C2: A-REND-1 MUST fit the camera to the bounding box of the finished part, or of the part's sketches while it has no body, and use that camera for every step of the part.
C3: A-REND-1 MUST fill in orange the faces that the step made or changed in extent, and draw the others in the neutral part colour.
C4: A-REND-1 MUST key each picture by the hash of its step, the camera and the theme, and draw it again only when the key changes.
C5: A-REND-1 MUST draw pictures only when no preview or rebuild job is running, starting with the steps visible in the bar.
C6: A-UI-1 MUST show the old picture with a spinner until the new one is ready.
C7: A-UI-1 MUST show a failed step with a red frame, a warning triangle and a cross, and steps that are not built in grey with a dashed frame.
C8: A-UI-1 MUST show or hide the pictures by the "Show step pictures" / "Hide step pictures" button at the end of the bar, which is a setting of the member that follows guided mode until it is chosen, and, when they are hidden, show name and value only; in a window lower than 640 px at 100 % (scaled with the interface) it MUST show name and value only and hide the button, without changing the setting.
C9: A-REND-1 MUST draw a sketch step as the shape of the step before it (none for a first step) with the sketch over it as a selected sketch shows in the model: its plane as a light rectangle around its shapes, its regions lightly filled and its shapes in the accent colour; a sketch without shapes shows its plane alone, as large as the origin planes. Its picture is keyed also by the drawing of the sketch.
V1: The number of pictures drawn after an edit equals the number of changed steps.
