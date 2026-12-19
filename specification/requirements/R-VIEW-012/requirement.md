---
id: R-VIEW-012
title: Measure tool
status: active
version: 0.14.2
rev: 1
page: REQ.VIEW
slot: reqs
order: 12
source: [F-VIEW-7.AC1, F-VIEW-7.AC3, F-VIEW-7.AC5, F-VIEW-7.C4, F-VIEW-7.C5, SRC-18#p28, SRC-32]
constrained_by: [A-UI-1, A-REND-1]
design: [SCR-SHELL-10, UC-SHELL-11, UXR-SHELL-003.C2]
requires: [R-VIEW-011, R-VIEW-004]
hash: 85d8dc2ceb65
pins: [specification@0.17.2]
refs: [A-REND-1, A-UI-1, UXR-SHELL-003]
---

C1: A-UI-1 MUST start Measure from the toolbar, from View ▸ Measure, from command search and with Shift+M outside a sketch (inside one Shift+M is Midpoint, as UXR-SHELL-003 C2 leaves the keys there to the sketch), in the Model and Assembly workspaces and while a sketch is open.
C2: A-UI-1 MUST show the size of the first pick at once, and the value between the two after the second.
C3: A-UI-1 MUST start a new measurement with the next click after two picks, and stay in the tool until Esc or "Done".
C4: A-UI-1 MUST show values in the project's units with the number of decimals used for its dimensions.
C5: A-UI-1 MUST copy a value with its unit to the clipboard with "Copy".
C6: A-REND-1 MUST draw a line between the two nearest points, or an arc for an angle, with the value on a label, in the grey of reference dimensions and in front of the model.
C7: A-UI-1 MUST update a shown measurement after the model changes, and clear a pick whose geometry is gone with the message "The picked edge is gone", or face, or point.
C8: A-UI-1 MUST NOT add a history step, mark the project as changed, or keep measurements in the file.
C9: A-UI-1 MUST show the value within 100 ms of the click for a model of 200 features on the hardware floor.
C10: A-UI-1 MUST leave the running command or open sketch as it was when Measure closes.
V1: A member measures three sizes in a row and the project still shows no unsaved change.
