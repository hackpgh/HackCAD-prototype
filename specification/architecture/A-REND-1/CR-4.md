---
id: A-REND-1.CR-4
target: A-REND-1
kind: correction
version: 0.17.2
date: 2026-12-19
issue: "#258"
summary: "audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250)"
from: 9ea7fc4d8e00
to: 2994fbf72ea7
---

## Clauses

@ P2 edit
~ provides: scene — bodies with the hovered and selected items, the origin planes, and layers (grids, sketch lines and fills), areas and pictures laid over the model; ghosts of the top's edges in the bottom view; {+a +}ghost [-previews,-]{+preview as one more body drawn translucent;+} toolpaths, height fields and display modes are not built yet
@ P5 edit
~ provides: `picture(scene, view)` — off-screen pictures, used by tests and where there is no display window; {+the +}history step pictures [-and-]{+are drawn this way (R-HIST-011); file+} thumbnails are not built yet

## Files

(none)
