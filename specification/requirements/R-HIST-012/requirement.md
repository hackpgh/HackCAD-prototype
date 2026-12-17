---
id: R-HIST-012
title: Enlarge a step and compare it side by side
status: active
version: 0.10.38
rev: 1
page: REQ.HIST
slot: reqs
order: 12
requires: [R-HIST-011, R-HIST-008]
source: [F-HIST-3.AC3, F-HIST-3.AC4]
constrained_by: [A-UI-1, A-REND-1, A-EVAL-1]
design: [SCR-MODEL-02.E6, SCR-MODEL-02.I2, SCR-MODEL-02.I6, SCR-MODEL-03]
hash: 0c54494e4d24
pins: [specification@0.10.28]
refs: [A-REND-1, A-UI-1]
---

C1: A-UI-1 MUST show an enlarged picture in the viewport's lower-right corner after a step has been hovered for 500 ms, and remove it when the pointer leaves the step and the picture.
C2: A-UI-1 MUST NOT change the rollback position or the document by hovering or by Split view.
C3: A-UI-1 MUST open Split view with V for the hovered or selected step, with that step on the left and the 3D view itself on the right, which shows the finished part or, while the history is rolled back, the part as rolled back, and close it with V.
C4: A-REND-1 MUST draw both panes from cached shapes, with the step's change in orange on the left.
C5: A-UI-1 MUST move both cameras together while they are linked, which is the default, and separately after "Cameras linked" is clicked.
C6: A-UI-1 MUST allow orbit, pan, zoom, section and measure in both panes, and no editing in the left one.
C7: A-UI-1 MUST change only the left pane when another step is clicked while Split view is open.
C8: A-UI-1 MUST close Split view and open the step that made a face when that face is clicked in the left pane.
V1: The document revision is the same before and after a session with hover and Split view.
