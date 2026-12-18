---
id: R-VIEW-012
title: Measure tool
status: active
version: 0.3.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 12
source: [F-VIEW-7.AC1, F-VIEW-7.AC3, F-VIEW-7.AC5, F-VIEW-7.C4, F-VIEW-7.C5, SRC-18#p28, SRC-32]
constrained_by: [A-UI-1, A-REND-1]
design: [SCR-SHELL-10, UC-SHELL-11, UXR-SHELL-003.C2]
requires: [R-VIEW-011, R-VIEW-004]
hash: 0e90087d6f24
pins: [specification@0.12.6]
---

C1: A-UI-1 MUST start Measure from the toolbar, from View ▸ Measure, from command search and with Shift+M, in the Model and Assembly workspaces and while a sketch is open.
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
<!-- file: TC-1.md -->
---
id: TC-1
title: One pick, two picks, next measurement
verifies: [C1, C2, C3, C6]
---

Qt Test, shell.

**Given** a 40 × 20 × 10 mm box with an 8 mm hole, in a project in mm.
**When** Shift+M is pressed, the hole's edge is clicked, then two opposite corners of the box, one after the other, following a "Clear".
**Then** the panel first shows "Diameter 8 mm" and radius 4 mm; then "Distance 45.83 mm" with 40, 20 and 10 mm along X, Y and Z, and a grey line with a label between the corners. A further click on an edge shows only that edge's length. Each of the other three ways to start opens the same panel.
<!-- file: TC-2.md -->
---
id: TC-2
title: Units and copying
verifies: [C4, C5]
---

Qt Test, shell.

**Given** a project in inches whose dimensions show three decimals, and two faces 25.4 mm apart.
**When** they are measured and "Copy" is clicked.
**Then** the panel shows 1.000 in, as a dimension between the same faces would, and the clipboard holds "1.000 in".
<!-- file: TC-3.md -->
---
id: TC-3
title: The model changes
verifies: [C7]
---

Qt Test, shell.

**Given** the top and bottom faces of a 10 mm high box measured, with the panel open.
**When** the height is changed to 12 mm, then an edge made by a fillet is measured and the fillet is deleted.
**Then** the value becomes 12 mm; after the deletion the pick is cleared and the panel says "The picked edge is gone".
<!-- file: TC-4.md -->
---
id: TC-4
title: Nothing is changed
verifies: [C8, C10]
---

Qt Test, shell.

**Given** a saved project with a sketch open and a line half drawn.
**When** Measure is started, three sizes are read and Esc is pressed twice.
**Then** the project shows no unsaved change, the history has the same steps, the saved file is byte-identical after saving again, and the line can be finished from its first point.
<!-- file: TC-5.md -->
---
id: TC-5
title: Fast enough
verifies: [C9]
---

Qt Test, shell, on the hardware floor.

**Given** the 200-feature benchmark model.
**When** 20 pairs of faces are measured.
**Then** the time from click to shown value is at most 100 ms for at least 19 of them.
<!-- file: prose.md -->
**Requirement.** Measure starts from the toolbar, the View menu, command search or Shift+M, and also works while a sketch is open. The first click shows that thing's own size. The second shows the distance or angle between the two, with a grey line or arc and a label in the viewport. The next click starts over, so several sizes can be checked in a row. Esc clears, and a second Esc or "Done" closes the tool.

Values use the project's units and decimals and can be copied. If the model changes, the value follows; if a picked edge no longer exists, the panel says so instead of showing an old number. Nothing is added to the history or the file, and an open sketch continues where it was.

**Rationale.** The reference guide gives Measure the key M (SRC-18#p28), but M is Joint in the UX design (SRC-16#p34). Shift+M keeps both without giving a key two meanings. The grey matches reference dimensions, which are also values that drive nothing. The 100 ms limit, the key and the Copy button are assumed.

**Verification.** Qt Test drives the picks and checks the label, the clipboard and the unsaved-change mark.
