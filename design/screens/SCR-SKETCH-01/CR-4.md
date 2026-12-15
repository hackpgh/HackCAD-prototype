---
id: SCR-SKETCH-01.CR-4
target: SCR-SKETCH-01
kind: revision
version: 0.7.2
date: 2026-12-15
issue: "#16"
summary: "as built (#16): closing and adding tangents to splines, sizes that go to the corner of a fillet, what a trim leaves, IDs never used again, one undo step for each change, points on the mirror line, and how the five tools are used"
pins: [definition@0.4.0]
from: 9503cea95fdc
to: 7eab180c67c9
---

## Clauses

@ I8 replace
- hold T and drag across pieces to remove them; hold Shift as well to extend instead
+ hold T and click a piece or drag across several to remove them, with any tool, or use the Trim tool; hold Shift as well to extend instead; what would go is marked first; while something is begun, T says to end it with Esc first
@ I13 insert after I12
+ Spline: click point after point and end with a double-click or Enter, or close it with a click on the first point; without a tool, a double-click on a spline adds a point, and Delete or Backspace takes the selected points away, with anything else selected it says to hold T
@ I14 insert after I13
+ Fillet: click a corner, then click how round it becomes or type the radius; the new corner is shown before the click, and the largest radius that fits stands below the field when the typed one does not
@ I15 insert after I14
+ Offset: click a line, an arc or a circle, which takes the whole chain, or begin with a selection; then click where the copy goes or type the distance, where a minus turns it to the other side
@ I16 insert after I15
+ Mirror: begin with a selection, or click the shapes and press Enter; then click the line to mirror across

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 Every region is shaded, also one inside a circle or a slot, which the mockup leaves plain. The crossing's message is shown to everybody, with or without guidance, because it is a fact about the sketch and no instruction.
+
+The tools that change a drawing mark under the pointer what a click would take and show the result before it is made. One that cannot do what is asked says why in the hint bar or below the field, and changes nothing. Trim and Fillet say how many rules they had to remove.
```
