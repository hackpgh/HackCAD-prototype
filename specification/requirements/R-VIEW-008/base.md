---
id: R-VIEW-008
title: See-through parts in front of the selection
status: active
version: 0.2.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 8
source: [F-VIEW-4.AC1, F-VIEW-4.AC2, F-VIEW-4.AC3, F-VIEW-4.C1, F-VIEW-4.C2, F-VIEW-4.C3, SRC-15#p30, SRC-16#p6, SRC-16#p9, SRC-26#p14]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-08.E5, UC-SHELL-05, FL-SHELL-05]
requires: [R-VIEW-005, R-VIEW-007]
hash: 6f1354985ec6
pins: [specification@0.21.3]
---

C1: A-REND-1 MUST draw every part that covers any of the selected or moving part on screen with a fill of 12 % opacity in its own colour and dashed edges.
C2: A-REND-1 MUST draw the selection solid with its blue outline, and all other parts as usual.
C3: A-REND-1 MUST update which parts are faded when the camera, the selection or a part moves, within 100 ms, and MUST NOT flicker while a part is near the limit.
C4: A-UI-1 MUST apply this in Model, Assembly and Motion in both shaded modes, and end it when the selection is cleared.
C5: A-UI-1 MUST report it in the status block as "Parts in front are see-through".
C6: A-UI-1 MUST let a click on a faded part pick what is behind it when that is the selected part, and otherwise the faded part.
V1: With the lift panel selected, the front apron is faded and the back apron is not.
<!-- file: TC-1.md -->
---
id: TC-1
title: Only what is in front
verifies: [C1, C2, C5]
---

Qt Test, shell (SRC-26#p14, step 13).

**Given** a table with a front apron, a back apron and a lift panel between them, in front view.
**When** the lift panel is selected.
**Then** the front apron's fill is 12 ± 2 % and its edges are dashed; the back apron is drawn as before; the panel is solid with a blue outline; and the status block reads "Parts in front are see-through".
<!-- file: TC-2.md -->
---
id: TC-2
title: Follows and ends
verifies: [C3, C4, C6]
---

Qt Test, shell.

**Given** the panel selected.
**When** the view is turned to the back; the panel is clicked through the apron and dragged; the view is moved back and forth by 0.5° around the angle where the apron just covers the panel; and then empty space is clicked.
**Then** from the back only the back apron is faded; the panel moves, not the apron; the apron changes state at most once per second; and at the end every part is as before. The same holds in Model and Motion.
<!-- file: prose.md -->
**Requirement.** When a part is selected or moving, every part that covers any of it on screen is drawn see-through: a fill of about 12 % in its own colour and dashed edges. The selection stays solid with its blue outline, and all other parts look normal. This follows the camera, the selection and the motion within 0.1 seconds, without flicker. It applies when modelling, assembling and testing motion, and ends when the selection is cleared. The status block says "Parts in front are see-through". A click where the selected part is visible through a faded one picks the selected part, so it can be dragged (assumed).

**Rationale.** In the coffee table tutorial (SRC-26#p14, step 13) the mechanism moves behind the front apron (UF-80).

**Verification.** Image checks on a small assembly.
