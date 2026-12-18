---
id: SCR-MODEL-03
title: Split view
status: active
version: 0.10.1
rev: 3
area: MODEL
maturity: draft
serves: [F-HIST-3]
satisfies: [F-HIST-3.AC4]
source: [SRC-16#p28, SRC-18#p20, SRC-28#p6]
hash: c9cd4bc33488
pins: [definition@0.5.1, design@0.10.8]
---

E1: Left pane | the part after the chosen step, with that step's change in orange | label "Step 4 of 7 · Shell 1" at the left of the row above the panes; read-only.
E2: Right pane | the 3D view itself, which shows the part at the end of the history, or as rolled back while the history is rolled back | label "Finished part", or "Part as rolled back", at the right of the row above the panes.
E3: "Cameras linked" chip | in the middle of the row above the panes | click to unlink; then it reads "Cameras separate".
E4: "Close split (V)" button | at the right end of the row above the panes | returns to the single view.
S1: opened: the panes are equal in width and start with the camera of the single view.
S2: step not built: the left pane shows the last built state before it and the line "Shell 1 could not be built".
S3: last step chosen: both panes show the same model; the left one still marks its change in orange.
I1: entry: V, or Split view on the hover preview; the same key closes it.
I2: orbit, pan, zoom, section and measure work in both panes; while the cameras are linked, moving one moves the other.
I3: click another step in the History bar → the left pane changes to it; the history is not rolled back.
I4: click a face in the left pane → Split view closes and the step that made it opens for editing through the normal banner.
I5: Esc closes the split view when no tool is active.
A1: F6 moves the focus between the panes; each pane is announced with its label.
