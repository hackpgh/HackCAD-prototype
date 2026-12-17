---
id: R-SKT-016
title: The sketch shows free, defined and in conflict
status: active
version: 0.10.4
rev: 1
page: REQ.SKT
slot: reqs
order: 16
source: [F-SKT-3.C3, F-SKT-3.AC3, F-SKT-3.AC5]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-002, R-SKT-015]
design: [SCR-SKETCH-01.S2, SCR-SKETCH-01.S3, SCR-SKETCH-01.S4, SCR-SKETCH-01.A1, UXR-SKETCH-001]
hash: a2045116b87b
pins: [specification@0.10.28]
refs: [A-REND-1, A-UI-1, R-SKT-002]
---

C1: A-REND-1 MUST draw free entities in blue with open handles, and fully defined ones in ink (black or white by theme) with solid handles.
C2: A-REND-1 MUST draw the entities and dimensions of an unresolved conflict in red with a warning triangle.
C3: A-REND-1 MUST draw projected geometry in dashed blue with a link mark, and construction geometry in thin dashes of its own state's colour.
C4: A-REND-1 MUST update the states in the frame that follows a solve.
C5: A-UI-1 MUST take every state from the solver's report of R-SKT-002, and not compute it a second time.
C6: A-REND-1 MUST keep the free, defined and conflict colours at a contrast of at least 3:1 against the canvas in the light, dark and high-contrast themes.
C7: A-UI-1 MUST name in the hint bar the constraints of a conflict, and ask to remove one of them, while no tool is active and nothing is selected.
V1: State item names are read after each edit, and a greyscale capture keeps the states apart.
