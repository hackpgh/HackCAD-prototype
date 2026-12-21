---
id: UC-MODEL-03
title: Find and fix the step that spoiled the shape
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
persona: all
serves: [F-HIST-1, F-HIST-3, F-HIST-4]
realizes: [F-HIST-1.UC-1, F-HIST-3.UC-1, F-HIST-3.UC-2, F-HIST-4.UC-2]
satisfies: [F-HIST-1.AC1, F-HIST-1.AC2, F-HIST-3.AC2, F-HIST-3.AC3, F-HIST-3.AC4, F-HIST-4.AC4]
screens: [SCR-MODEL-02, SCR-MODEL-03, SCR-MODEL-04]
flow: FL-MODEL-03
source: [SRC-16#p28, SRC-18#p20, SRC-18#p21]
hash: bd76089a6fe0
pins: [definition@0.10.2, design@0.15.11]
---

G1: Find the step that made a wrong shape and change it.
P1: The part has several steps.
T1: The member sees a wrong shape.
S1: The member scans the pictures in the History bar (SCR-MODEL-02); each shows its change in orange.
S2: The member hovers a step; its larger picture appears at the lower right of the viewport and the model does not move.
S3: The member presses V; Split view (SCR-MODEL-03) shows that step on the left and the finished part on the right, turning together.
S4: The member double-clicks the step; the banner (SCR-MODEL-04) reads "Editing step 4 of 7 · Shell 1".
S5: The member changes the value and clicks Back to latest.
X1: S1 — pictures are hidden → names and values are shown, and the picture appears on hover.
X2: S2 — the member knows the face but not the step → right-click the face ▸ Edit lists the steps that made it, newest first.
X3: S4 — the member single-clicks → the history rolls back to that step, and new steps are inserted there.
O1: The step is changed, the later steps are rebuilt, and the view is back at the end of the history.
