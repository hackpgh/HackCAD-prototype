---
id: R-FEAT-009
title: Show a ghost while dragging or typing
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 9
requires: [R-FEAT-008, R-FEAT-002]
source: [F-FEAT-2.AC1, F-FEAT-2.AC2, F-FEAT-2.AC3, F-FEAT-2.AC4, F-FEAT-2.AC5]
constrained_by: [A-UI-1, A-REND-1, A-PRM-1, A-HELP-1]
design: [SCR-MODEL-05.E8, SCR-MODEL-05.E9, SCR-MODEL-05.E10, SCR-MODEL-05.S2, SCR-MODEL-05.S3, SCR-MODEL-05.S4, SCR-MODEL-05.I2, SCR-MODEL-05.I3, SCR-MODEL-05.I4, UXR-MODEL-001]
hash: f7cee6a66b72
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST show a ghost from the first valid input of every solid tool and renew it after each drag movement and keystroke that changes a value.
C2: A-REND-1 MUST draw the ghost translucent in the preview blue with dashed edges, and the material removed by a cut as a ghost of the removed volume.
C3: A-UI-1 MUST keep the floating value, the field in the panel and the ghost equal at all times, whichever the member changes.
C4: A-UI-1 MUST round a dragged value to a step that fits the zoom (0.1, 0.5, 1 or 5 mm; 1/32, 1/16, 1/8 or 1/4 in) and take a typed value exactly.
C5: A-UI-1 MUST change Join to Cut when the drag goes into the body and back when it comes out, unless the member has chosen the operation by hand.
C6: A-UI-1 MUST turn the ghost red and show the one-line reason when the value cannot be built, and ignore Enter until it can.
C7: A-UI-1 MUST commit with Enter or OK only, cancel with Esc, and leave document and undo list unchanged after a cancel.
V1: The same scripted drag, typing and cancel run for every solid tool.
