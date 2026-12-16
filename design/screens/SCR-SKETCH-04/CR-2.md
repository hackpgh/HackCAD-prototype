---
id: SCR-SKETCH-04.CR-2
target: SCR-SKETCH-04
kind: correction
version: 0.8.6
date: 2026-12-16
issue: "#22"
summary: "as built (#22): keys of a new row, order and groups in the menu, what stays when the panel closes; only Variants and the links to profiles still wait"
pins: [definition@0.4.3]
from: 0b33ced694c9
to: 5764eb112ec0
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Both styles use the same lines, arrows and places. Only the words change, so switching never moves anything.
+
+Built so far (#22), on the sizes that the drawing tools make: the purple name and its uses on hover (S2), and the menu of a label with Make parameter…, Use one parameter ▸, Change r_corner… (all its uses), Change only this size…, Show uses ▸ and Remove rule. Several sizes are chosen with Shift. An entry that cannot be used is disabled and says why. A double-click opens a small dialog with the value field under the label; typing on the label itself, placing and moving labels, the two styles, Flip, Switch R / Ø and Make reference or driving come with the Dimension tool (issue 24).
```
