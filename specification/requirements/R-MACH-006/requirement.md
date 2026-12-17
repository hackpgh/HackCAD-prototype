---
id: R-MACH-006
title: Mark faces as machined
status: active
version: 0.2.0
rev: 0
page: REQ.MACH
slot: reqs
order: 6
source: [F-MACH-4.C1, F-MACH-4.C2, F-MACH-4.AC1, F-MACH-4.AC2, F-MACH-4.AC3]
constrained_by: [A-DOC-1, A-NAME-1, A-REND-1, A-UI-1, M-BODY-1]
design: [SCR-MACH-04.E1, SCR-MACH-04.E2, SCR-MACH-04.E3, SCR-MACH-04.S1, SCR-MACH-04.I1, SCR-MACH-04.I2, SCR-MACH-04.I3, SCR-MACH-04.A1]
hash: 111b4251e05a
pins: [specification@0.10.28]
---

C1: A-DOC-1 MUST store on a face a machined mark with a finish Ra in µm: 0.8, 1.6, 3.2, 6.3 or a typed value above 0; 3.2 is the default.
C2: A-DOC-1 MUST mark or unmark all selected faces as one undoable step, without changing geometry.
C3: A-NAME-1 MUST keep the mark on the same face after a rebuild, give it to every piece when the face is split, and list lost marks in the rebuild's notes.
C4: A-REND-1 MUST tint marked faces pale green and draw a finish symbol on each, and leave both out when the view setting is off.
C5: A-DOC-1 MUST give the list of marked faces with their finish to other components.
C6: A-UI-1 MUST list the marked faces with their finish and highlight a face when its row is hovered.
V1: Marks keep to their faces through edits, are visible by tint and symbol, and can be read by others.
