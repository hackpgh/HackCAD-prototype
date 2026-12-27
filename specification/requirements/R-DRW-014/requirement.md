---
id: R-DRW-014
title: Pictures of the sheets in the sheet list
status: active
version: 0.21.0
rev: 0
page: REQ.DRW
slot: reqs
order: 14
hash: 1fd25e5a7596
source: [SRC-45, F-DRW-1.C9, F-DRW-1.AC10]
constrained_by: [A-DRW-1, A-UI-1]
design: [SCR-DRAW-01.E2, SCR-DRAW-01.I14]
requires: [R-DRW-003]
pins: [specification@0.21.3]
---

C1: A-UI-1 MUST show in the sheet list a picture of each sheet in the shape of its paper, with its name and paper size.
C2: A-UI-1 MUST bring the picture up to date within 2 s after the sheet stopped changing, also when a change of the part changed it.
C3: A-UI-1 MUST draw the pictures without holding up the window for more than 16 ms at a time, and only for sheets whose content changed.
C4: A-UI-1 MUST show the picture as white paper in every theme, and mark the chosen sheet by more than colour.
V1: The pictures follow the sheets in a project with several of them.
