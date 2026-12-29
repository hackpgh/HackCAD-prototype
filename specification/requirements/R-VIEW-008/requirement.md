---
id: R-VIEW-008
title: See-through parts in front of the selection
status: active
version: pending
rev: 1
page: REQ.VIEW
slot: reqs
order: 8
source: [F-VIEW-4.AC1, F-VIEW-4.AC2, F-VIEW-4.AC3, F-VIEW-4.C1, F-VIEW-4.C2, F-VIEW-4.C3, SRC-15#p30, SRC-16#p6, SRC-16#p9, SRC-26#p14]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-08.E5, UC-SHELL-05, FL-SHELL-05]
requires: [R-VIEW-005, R-VIEW-007]
hash: bf6bda290e0d
pins: [specification@0.21.3]
refs: [A-REND-1, A-UI-1]
---

C1: A-REND-1 MUST draw every part that covers any of the selected or moving part on screen with a fill of 12 % opacity in its own colour and dashed edges.
C2: A-REND-1 MUST draw the selection solid with its blue outline, and all other parts as usual.
C3: A-REND-1 MUST update which parts are faded when the camera, the selection or a part moves, within 100 ms, and MUST NOT flicker while a part is near the limit.
C4: A-UI-1 MUST apply this in Model and Assembly, and in Motion once it exists, in both shaded modes, and end it when the selection is cleared.
C5: A-UI-1 MUST report it in the status block as "Parts in front are see-through: N" with their number and names, and in its pill as "N see-through".
C6: A-UI-1 MUST let a click on a faded part pick what is behind it when that is the selected part, and otherwise the faded part.
V1: With the lift panel selected, the front apron is faded and the back apron is not.
