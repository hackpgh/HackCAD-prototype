---
id: UC-SKETCH-10.CR-1
target: UC-SKETCH-10
kind: correction
version: 0.16.3
date: 2026-12-21
issue: "#300"
summary: "as built (#300): the origin dialog is a small window that closes on a click elsewhere, a formula is worked out once, the letter O stands at the lower right of the mark, Dimension takes the mark as a point, and rules keep the origin of their making in from"
pins: [definition@0.11.0]
from: fb4aff4a87e9
to: 0134d0f205ed
---

## Clauses

@ S4 edit
~ [-Dimension-]{+Take+} [-from-]{+Dimension, click+} a point [-to-]{+and then+} the [-origin;-]{+origin mark, and place the label;+} it reads the distance from the corner.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
-TODO — what explains this use case (not obligations: those are clauses).
+The plan on paper counts from a corner, and the sketch counts from wherever the plane has its zero. Rather than moving the drawing, the member tells the sketch where to count from.
+
+Only what is read changes: the numbers on the rulers, the grid, and the dimensions and locks made to the origin from then on. The shapes stay where they are in the model, and a rule made earlier says in the rule list that it counts from where the origin was, or from the plane's 0,0.
```
