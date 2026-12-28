---
id: SCR-WOOD-08.CR-3
target: SCR-WOOD-08
kind: correction
version: pending
date: 2026-12-28
issue: "#81"
summary: "as built (#81): the empty layout names the first action, also after it was stopped"
pins: [definition@0.12.3]
from: 75df5f5f40e1
to: 2f5b2c8ae35f
---

## Clauses

@ S5 edit
~ state working: → "Working out the layout…"; the other tabs and the view can be used [-meanwhile-]{+meanwhile; stopped before the first layout is ready → "No layout yet · Click Optimise"+}
@ S7 edit
~ state no lumber: no part has a stock → "Nothing to buy yet · Give the parts a stock" in the order, and no part from a sheet → "No parts from [-sheets"-]{+sheets · Give a part a sheet stock"+} in the layout

## Files

(none)
