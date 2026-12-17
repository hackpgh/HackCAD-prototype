---
id: R-SKT-015
title: Enter and leave sketch mode
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 15
source: [F-SKT-1.AC1, F-SKT-2.C3]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-005]
design: [SCR-SKETCH-01.E1, SCR-SKETCH-01.E2, SCR-SKETCH-01.E3, SCR-SKETCH-01.I1, SCR-SKETCH-01.I2, SCR-SKETCH-01.S1, SCR-SKETCH-01.A3, UXR-SKETCH-002]
hash: 8e8d10f66e48
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST open sketch mode when S is pressed or Sketch is clicked with a planar face or a plane selected, and ask for a face or plane in the hint bar when nothing is selected.
C2: A-REND-1 MUST turn the camera to look along the sketch's normal with its X axis to the right, within 400 ms, or at once when the OS asks for reduced motion.
C3: A-REND-1 MUST show a grid in project units on the sketch plane while the sketch is open.
C4: A-UI-1 MUST replace the Model toolbar with the sketch toolbar, with Finish sketch at its right end behind a green border and a check mark.
C5: A-UI-1 MUST finish the sketch on Finish sketch, on Enter when no tool or field is active, and on Esc when no tool is active and nothing is selected.
C6: A-REND-1 MUST restore the camera to its position before the sketch was opened, when the sketch is finished.
C7: A-UI-1 MUST remove a sketch from the project when it is finished with no geometry.
C8: A-UI-1 MUST apply the sketch meaning of a shared key while a sketch is open, and the workspace meaning otherwise.
V1: A scripted session enters, draws and leaves by each route, and the toolbar, camera and document state are read after each.
