---
id: SCR-SKETCH-01.CR-8
target: SCR-SKETCH-01
kind: correction
version: 0.8.5
date: 2026-12-16
issue: "#20"
summary: "as built (#20): projected edges, their links and what happens when a source is lost"
pins: [definition@0.4.3]
from: 9c7c83311b9f
to: 144d150a3af8
---

## Clauses

@ E1 edit
~ Sketch toolbar | fixed order: Line, Rectangle, Circle, Arc, Slot, Polygon, Ellipse, Spline, Text, then Project, Offset, Trim, Fillet, Mirror, Sketch pattern, Construction, then Dimension and Constrain ▾ | replaces the Model toolbar while a sketch is open; the active tool is highlighted; Text, [-Project, -]Sketch pattern and Dimension are greyed and say "‹tool› comes in a later version"; every other tool has a tooltip with its name, its key and what it does
@ E9 edit
~ Projected geometry | copied edges | [-dashed-]{+long+} blue{+ dashes+} with a link mark; [-snaps-]{+takes rules+} and [-takes-]{+can+} [-rules,-]{+be snapped to,+} cannot be [-dragged-]{+dragged; the hint bar names a selected one with its part, for example "Projected edge 3 of Motor follows the part"+}
@ S6 edit
~ state source lost: a projected edge's source is gone → the edge is grey dashed with a broken-link mark; the hint bar reads "1 projected edge lost its [-source"-]{+source", or the number of edges, and that a right-click repairs it+}
@ I17 insert after I16
+ Project: click an edge, or a face for all its edges, of any part; what would come is shown first, and what cannot be projected says why; the tool stays on until Esc
@ I18 insert after I17
+ right-click a projected edge ▸ Break link: makes it an ordinary shape that is locked in place; for one that lost its source also ▸ Pick a new source, then click the edge it follows from now on

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -9 +9,3 @@
 The tools that change a drawing mark under the pointer what a click would take and show the result before it is made. One that cannot do what is asked says why in the hint bar or below the field, and changes nothing. Trim and Fillet say how many rules they had to remove.
+
+A projected edge carries no label beside it, which the mockup shows: the hint bar, the rule list and the conflict card name it instead, so many projected edges do not cover the drawing.
```
