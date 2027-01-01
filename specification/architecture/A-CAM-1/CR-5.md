---
id: A-CAM-1.CR-5
target: A-CAM-1
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: The board milling job is built from imported files; its commands and views (#100)
from: f0584783b910
to: a35de68da89f
---

## Clauses

@ P1 edit
~ provides: the view `toolpaths` — for each operation its moves, layers, time, warnings and the places that the bit does not reach, or the reason why there is no path; cancellable, and only what changed is worked out again; built for every cut from above with a flat, a pointed or a drilling bit, pin holes [-included;-]{+included, and for the isolation of a circuit board;+} not for reliefs[- and circuit boards-]
@ P6 replace
- provides: board milling job — isolation per side, one drill operation per hole size, and outline with tabs last; not built
+ provides: board milling job — isolation per side, one drill operation per hole size, and outline with tabs last: the commands `import_board` and `add_board_job`, and the views `board_import`, which says what the files hold before anything is made, and `board_milling`, which gives the width of a cut, the narrow gaps and what would fit; from imported files, not yet from a board of the project

## Files

(none)
