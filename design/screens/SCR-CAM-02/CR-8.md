---
id: SCR-CAM-02.CR-8
target: SCR-CAM-02
kind: revision
version: pending
date: 2026-12-30
issue: "#425"
summary: "as built (#425): a setup starts from the blank as the setups before leave it, and says what has to be cut first"
pins: [definition@0.12.4]
from: 843461b4297f
to: 5cf0f133e0a4
---

## Clauses

@ E2 edit
~ What the cut asks and its depth | operation | The depth, and for each kind what its bit has to do: narrowest place, inside corner, hole, screw head, angle or line width. Use selection takes the faces that are selected in the view, a line says how many shapes the cut has, and the sizes come from the model; a typed value replaces the model's for this operation, and Reset to model gives it back. The depth, shown and typed, counts from the top of the blank as it lies on the machine; a line below it says so and, where the part begins lower, by how much and how deep the cut is in the part, such as "Counted from the top of the blank as it lies on the machine. The part begins 1/4 in lower, so this is 3/8 in into the part."; it also says when the bit goes on below the blank, [-and -]that a V-carve goes less deep where the shape is [-narrow.-]{+narrow, and what has to be cut first when a setup before makes the blank thinner.+} The depth of a countersink and of engraved lines follows from their width and the angle of the bit and is only to be read. A contour also has its side (Outside, Inside, On the line), a pocket and a facing their stepover, a facing also its number of passes, and a drilled, bored or tapped hole how far the bit goes on below the blank where the hole goes through. A drill of another size than the hole is named with the difference, such as "The hole is 0.236 in wide and this drill 1/4 in: 0.014 in too wide.", and makes no path until "Use this drill all the same" is ticked; another bit takes the tick away

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -9 +9,3 @@
 **As built (#423).** The depth has one starting place, the top of the blank as it lies on the machine, and the panel names it below the number. A member can put a caliper or the touch plate there before anything is cut. The line also tells how deep the cut is in the part, because that is the number on the drawing. Before, the panel showed the depth from the top of the blank and took a typed one from the top of the part, so typing the shown number gave a deeper cut when the blank was thicker.
+
+**As built (#425).** The top of the blank is the one that the setups before leave. The line under the depth then also names what has to be cut first, because the number is wrong on a blank that was not faced yet.
```
