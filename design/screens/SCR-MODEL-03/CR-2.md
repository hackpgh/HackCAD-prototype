---
id: SCR-MODEL-03.CR-2
target: SCR-MODEL-03
kind: correction
version: 0.8.21
date: 2026-12-17
issue: "#33"
summary: "as built (#33): step pictures and Split view — the pictures button at the end of the bar, the right pane is the 3D view itself (Part as rolled back), a face click closes the split, hc_fetch_shape_mesh, 128 x 88 in the bar"
pins: [definition@0.4.6]
from: 70ac1403a1ae
to: 56f325d2764e
---

## Clauses

@ E1 edit
~ Left pane | the part after the chosen step, with that step's change in orange | label "Step 4 of 7 · Shell [-1";-]{+1" at the left of the row above the panes;+} read-only.
@ E2 replace
- Right pane | the part at the end of the history | label "Finished part".
+ Right pane | the 3D view itself, which shows the part at the end of the history, or as rolled back while the history is rolled back | label "Finished part", or "Part as rolled back", at the right of the row above the panes.
@ E3 edit
~ "Cameras linked" chip | [-between-]{+in the middle of the row above+} the panes | click to unlink; then it reads "Cameras separate".
@ E4 edit
~ "Close split (V)" button | [-top-]{+at the+} right{+ end+} of the [-right-]{+row+} [-pane-]{+above the panes+} | returns to the single view.
@ I4 edit
~ click a face in the left pane →{+ Split view closes and+} the step that made it opens for editing through the normal banner.

## Files

(none)
