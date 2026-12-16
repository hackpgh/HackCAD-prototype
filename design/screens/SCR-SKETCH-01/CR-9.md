---
id: SCR-SKETCH-01.CR-9
target: SCR-SKETCH-01
kind: correction
version: 0.8.9
date: 2026-12-16
issue: "#24"
summary: "as built (#24): the Dimension tool is usable; the menu, the keys, Esc, the units of labels and three decimal places in inches as the app shows them"
pins: [definition@0.4.3]
from: 144d150a3af8
to: 555a30393927
---

## Clauses

@ E1 edit
~ Sketch toolbar | fixed order: Line, Rectangle, Circle, Arc, Slot, Polygon, Ellipse, Spline, Text, then Project, Offset, Trim, Fillet, Mirror, Sketch pattern, Construction, then Dimension and Constrain ▾ | replaces the Model toolbar while a sketch is open; the active tool is highlighted; [-Text,-]{+Text and+} Sketch pattern[- and Dimension-] are greyed and say "‹tool› comes in a later version"; every other tool has a tooltip with its name, its key and what it does

## Files

(none)
