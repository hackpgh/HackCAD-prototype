---
id: SCR-MODEL-01.CR-4
target: SCR-MODEL-01
kind: revision
version: 0.9.0
date: 2026-12-17
issue: "#228"
summary: "SRC-37 (#228 #229 #230): marks give way when small on screen, the hidden-marks count and the bodies switch in sketch mode; a selected sketch drawn in place in the Model workspace"
pins: [definition@0.5.0]
from: aab2c2ad6206
to: eafe4e99b3e6
---

## Clauses

@ meta.serves
- [F-HIST-2 (E5 S3 S4), F-FEAT-6 (E1 E2)]
+ [F-HIST-2 (E5 S3 S4), F-FEAT-6 (E1 E2), F-SKT-1 (E7 S5 I4)]
@ meta.satisfies
- [F-HIST-2.AC4, F-HIST-2.AC7]
+ [F-HIST-2.AC4, F-HIST-2.AC7, F-SKT-1.AC7]
@ meta.source
- [SRC-15#p34, SRC-15#p35, SRC-16#p4, SRC-16#p5, SRC-16#p14]
+ [SRC-15#p34, SRC-15#p35, SRC-16#p4, SRC-16#p5, SRC-16#p14, SRC-37]
@ E7 insert after E6
+ Sketch in place | the selected sketch, while no sketch is open | its plane as a rectangle in the plane colour, filled at 12 % with a 1 px border, reaching beyond the sketch's shapes by 15 % of their larger side on every side (an empty sketch: the size of the origin planes, about its origin); its shapes in the accent colour, closed regions lightly filled; at its origin a red X and a green Y arrow and a blue arrow along its normal, on the side a positive extrude goes, each 40 px long; beside the rectangle's corner nearest the bottom of the screen the label "Sketch 2 · on Top face of Extrude 1"; what a body hides of it is drawn dashed.
@ S5 insert after S4
+ a sketch selected: a sketch row in E1 or a card in the Sketches tab is selected → E7 shows; the camera does not move.
@ I4 insert after I3
+ a click on a sketch row of E1 or a sketch card of the Sketches tab selects that sketch (S5), and Shift+click adds another, each with its own E7; a click on empty space, Esc or another selection ends it; a double-click opens the sketch, which ends it.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 The banner takes its own strip instead of covering the model, because the view is a native window that other controls cannot lie over. It speaks for every part of the project, not only an active one, so that no failure goes unseen.
+
+A sketch is flat and has no body, so nothing in the view used to show where it is. Selecting one now draws it in place (E7): its plane around its shapes, its shapes, its axes, and an arrow for the side an extrude goes, so the member sees where the next step will happen before choosing it. The camera stays where it is, so the member sees the sketch in the model as they were looking at it.
```
