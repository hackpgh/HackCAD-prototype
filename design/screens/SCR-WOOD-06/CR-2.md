---
id: SCR-WOOD-06.CR-2
target: SCR-WOOD-06
kind: correction
version: pending
date: 2026-12-27
issue: "#79"
summary: "as built (#79): the turning profile and its 1:1 template"
pins: [definition@0.12.3]
from: 39c197a2a3b7
to: 648bc2d1942f
---

## Clauses

@ S4 insert after S3
+ state no way to turn it: the outline begins below the square top, the square top is as long as the blank, or a curve is no line or arc → the sentence that says what to change, such as "The outline starts 5 in from the top. Draw it up to 4 in, or keep the blank square down to 5 in"; all sentences of S1 to S4 that hold stand above Revolve leg, which is off
@ I1 replace
- entry: click a face of the blank ▸ "Sketch" ▸ "Turning profile"
+ entry: click a face of the blank ▸ "Sketch" ▸ "Turning profile", or the tool "Turning profile" in the woodworking toolbar, which asks for a long side of a square blank; opening the step of a turned part opens the sketch again
@ I2 edit
~ D, then a point of the outline → a [-diameter-]{+diameter,+} and {+then the field for +}its [-station-]{+station, which Esc leaves out+}
@ I3 replace
- Revolve leg → commits and returns to 3D
+ Revolve leg → commits and returns to 3D; for a part that is turned already only the field changes it, at once
@ A1 edit
~ each dimension{+ that Tab chooses+} is announced as "Diameter 1 1/2 inches at 6 inches from the top"

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-A sketch with a lathe's habits: an axis, diameters and stations.
+A sketch with a lathe's habits: an axis, diameters and stations. As built (#79) it is the usual sketch with a section Turning profile in Properties, and the first hint says how to begin, with Alt for a slight taper.
```
