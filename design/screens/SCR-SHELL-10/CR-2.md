---
id: SCR-SHELL-10.CR-2
target: SCR-SHELL-10
kind: correction
version: 0.12.1
date: 2026-12-18
issue: "#144"
summary: "as built (#144): TC-5 measures the rim of a cut 8 mm hole and deletes the cut, as HackCAD has no fillet yet; the test is named"
pins: [definition@0.7.0]
from: fd5641f16459
to: ab715bb68b6a
---

## Clauses

@ I1 edit
~ entry: Measure in the toolbar's Check group, View ▸ Measure, "Measure" in command search, or Shift+M{+ outside a sketch (in a sketch Shift+M is Midpoint)+}
@ I5 replace
- Esc clears the picks; a second Esc closes the tool
+ Esc clears the picks; a second Esc closes the tool; in a narrow window, where the panel covers the view, the first Esc closes the panel, as everywhere in the window

## Files

(none)
