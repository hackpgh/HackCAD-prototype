---
id: SCR-SKETCH-01.CR-6
target: SCR-SKETCH-01
kind: correction
version: 0.8.2
date: 2026-12-15
issue: "#17"
summary: "as built (#17): Constrain works, the filter keeps the marks of a conflict, the hint bar names the rules that fight, and the words of the list and the picker"
pins: [definition@0.4.3]
from: ea984c33acbf
to: 61908177bfb8
---

## Clauses

@ E1 edit
~ Sketch toolbar | fixed order: Line, Rectangle, Circle, Arc, Slot, Polygon, Ellipse, Spline, Text, then Project, Offset, Trim, Fillet, Mirror, Sketch pattern, Construction, then Dimension and Constrain ▾ | replaces the Model toolbar while a sketch is open; the active tool is highlighted; Text, Project, Sketch [-pattern, Dimension-]{+pattern+} and [-Constrain-]{+Dimension+} are greyed and say "‹tool› comes in a later version"; every other tool has a tooltip with its name, its key and what it does
@ E6 edit
~ Show all / Show dimensions / Show none | three-way toggle in the hint {+bar, the chosen one with a +}bar{+ at its foot+} | filters glyphs and dimension labels in the canvas, never the rules [-themselves-]{+themselves; the marks of rules that fight stay+}
@ S4 edit
~ state conflict: rules disagree → the items involved are red with a warning triangle, {+the hint bar reads "Remove one of the rules in red, they fight: ‹rules›", +}and DLG-SKETCH-03 is open
@ I8 edit
~ hold T and click a piece or drag across several to remove them, with any tool, or use the Trim tool; [-hold-]{+press+} Shift [-as-]{+after+} [-well-]{+T+} to extend [-instead;-]{+instead, as Shift and T together are the rule Tangent;+} what would go is marked first; while something is begun, T says to end it with Esc first

## Files

(none)
