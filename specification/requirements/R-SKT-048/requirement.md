---
id: R-SKT-048
title: Bodies can be hidden while a sketch is open
status: active
version: 0.12.1
rev: 1
page: REQ.SKT
slot: reqs
order: 48
source: [F-SKT-1.C8, F-SKT-1.AC8]
constrained_by: [A-EVAL-1, A-REND-1, A-UI-1]
requires: [R-SKT-015]
design: [SCR-SKETCH-01.E13, SCR-SKETCH-01.S10, SCR-SKETCH-01.I19, SCR-SKETCH-01.A4]
hash: 1d17f063c4ea
refs: [A-EVAL-1, A-REND-1, A-UI-1]
pins: [specification@0.19.16]
---

C1: A-UI-1 MUST show, while a sketch is open, a toggle button of 24 × 24 px at 100 % interface scale, growing with the scale, at the right end of the hint bar after the mark filter and the Guided · Standard switch, picturing a small solid box without words.
C2: A-UI-1 MUST give the toggle the tooltip "Hide bodies: see only the sketch" while the bodies are shown and "Show bodies: see the sketch on the model" while they are hidden, shown when the pointer rests on it and when the keyboard reaches it.
C3: A-REND-1 MUST leave every body of every part out of the view, so that none can be hovered or picked, while a sketch is open and the toggle is off, and keep the sketch, its grid, its projected geometry and its marks.
C4: A-UI-1 MUST keep the camera, the active tool and the selection when the toggle is clicked.
C5: A-EVAL-1 MUST rebuild the model after each change of the open sketch whether the bodies are shown or not.
C6: A-REND-1 MUST show the bodies while the Project tool, From part, Pick a new source or the picking of a new face for a lost face is active, and leave them out again when it ends while the toggle is off.
C7: A-UI-1 MUST store the choice per member, and not in the project, start a new member with the bodies shown, and apply it to every sketch opened afterwards.
C8: A-REND-1 MUST show the bodies outside sketch mode, whatever the choice is.
C9: A-UI-1 MUST give the toggle the accessible name "Show bodies" with its on or off state, put it in the tab order after the mark filter, and draw it on with a frame and a background and off without them.
V1: A sketch on a body is opened with the bodies shown and hidden; the bodies in the view, the camera, the tool, the rebuilt model and the member's setting are read after each click and after reopening.
