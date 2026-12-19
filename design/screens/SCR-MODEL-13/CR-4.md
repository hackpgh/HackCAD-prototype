---
id: SCR-MODEL-13.CR-4
target: SCR-MODEL-13
kind: correction
version: 0.12.8
date: 2026-12-18
issue: "#254"
summary: "as built (#254): Revolve takes the X, Y or Z line of the origin in the profile's plane and the sketch's own x and y as its axis; they are drawn while Revolve is open, lit under the pointer and named in the panel, and a click that takes nothing says why in the hint bar"
pins: [definition@0.7.0]
from: 01c2b1109466
to: c7919532290b
---

## Clauses

@ E2 replace
- Axis | a line of the profile's sketch, often its construction line | Revolve only; shows the line's name ("Line 5"); a straight edge of a body cannot be picked yet.
+ Axis | a line of the profile's sketch, often its construction line, the sketch's own x or y, or the X, Y or Z line of the origin in its plane | Revolve only; shows the line's name ("Line 5", "Sketch x", "Y"), "Click a line or an axis" while none is picked; while Revolve is open the origin's lines are drawn in their colours through the model and the sketch's x and y through its origin; once the profile is picked the one under the pointer lights and a click takes it; a straight edge of a body cannot be picked yet.
@ S1 edit
~ missing input: the hint bar asks for the next pick: "Click a closed region to turn" and "Now click the axis" [-(Revolve),-]{+(Revolve; a click on nothing: "That is not an axis. Click a line of the sketch, its x or y, or the X, Y or Z line of the origin"; on an origin line out of the profile's plane: "Z does not lie in the plane of Sketch 1. Click an axis in it"),+} "Click a closed region, or click the path for a round profile" and "Now click the path" (Sweep), "Click a closed region: the first profile" and "Now click the next profile" (Loft); then "Enter adds the step · Esc cancels", for Sweep and Loft "Click more to add them · Enter adds the step · Esc cancels".

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-As built (#30), the panels are the plain form of the Extrude properties: one row per pick, with a cross that clears it, the Operation as a list, and the picks listed in words so that a member can follow them without the view. Picking an edge of a body (E2, E4), the angle arrow (E3), Follow face (E6), guide curves (E8), the red bend of a sweep (S3) and dragging the matching points of a loft (S4) are not built yet; the core has Follow face and guide curves.
+As built (#30), the panels are the plain form of the Extrude properties: one row per pick, with a cross that clears it, the Operation as a list, and the picks listed in words so that a member can follow them without the view. Picking an edge of a body (E2, E4), the angle arrow (E3), Follow face (E6), guide curves (E8), the red bend of a sweep (S3) and dragging the matching points of a loft (S4) are not built yet; the core has Follow face and guide curves. Since #254 the axis can also be the X, Y or Z line of the origin or the sketch's own x or y, drawn while Revolve is open and lit under the pointer once the profile is picked.
```
