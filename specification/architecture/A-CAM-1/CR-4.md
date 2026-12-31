---
id: A-CAM-1.CR-4
target: A-CAM-1
kind: revision
version: pending
date: 2026-12-31
issue: 94
summary: "as built (#94): turned setups with pins, the pin check, the views setup_turn and side_export, and paths for pin holes"
from: 74bb167cdae9
to: f0584783b910
---

## Clauses

@ P1 edit
~ provides: the view `toolpaths` — for each operation its moves, layers, time, warnings and the places that the bit does not reach, or the reason why there is no path; cancellable, and only what changed is worked out again; built for every cut from above with a flat, a pointed or a drilling [-bit;-]{+bit, pin holes included;+} not for[- pin holes,-] reliefs and circuit boards
@ P4 replace
- provides: two-sided setups — flip axis, registration pins and pin alignment check
+ provides: two-sided setups — the commands `add_setup` and `change_setup` with flip axis and registration pins, the pin alignment check, and the views `setup_turn`, which gives the turn as words and pictures, and `side_export`, which draws one side as DXF or SVG

## Files

(none)
