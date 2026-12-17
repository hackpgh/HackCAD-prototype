---
id: F-SKT-1.CR-1
target: F-SKT-1
kind: additive
version: 0.5.0
date: 2026-12-17
issue: "#228"
summary: "SRC-37 (#228 #229 #230): marks give way when the sketch is small on screen; a selected sketch shows where it lies; bodies can be hidden while sketching"
from: 1a0377113ba5
to: 6ffd6c84b0f3
---

## Clauses

@ meta.source
- [SRC-15#p10, SRC-15#p14, SRC-15#p23, SRC-15#p45, SRC-16#p12, SRC-18#p19, SRC-20#p6, SRC-23#p8, SRC-27#p6, SRC-27#p8]
+ [SRC-15#p10, SRC-15#p14, SRC-15#p23, SRC-15#p45, SRC-16#p12, SRC-18#p19, SRC-20#p6, SRC-23#p8, SRC-27#p6, SRC-27#p8, SRC-37]
@ C7 insert after C6
+ Must: show where a sketch lies in the model, its plane, extent and orientation, when the member selects it outside the sketch (SRC-37).
@ C8 insert after C7
+ Must: let the member hide and show the solid model while drawing a sketch, without stopping the model from following the sketch (SRC-37).
@ AC7 insert after AC6
+ Selecting a finished sketch drawn on the side face of a box shows, without moving the view, that sketch's shapes on that side face, the extent of its plane, and the side an extrude would go to (UC-1). (SRC-37)
@ AC8 insert after AC7
+ While a sketch is open, one action hides every body of the model and the next shows them again; a size changed while they are hidden is already in the bodies when they come back, and the choice holds for the member's next sketch (UC-1). (SRC-37)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,5 @@
 When a face is too small to draw on or faces away, HackCAD offers a plane through it instead. A curved face offers a tangent plane at the point you picked, or a projected sketch.
+
+Select a finished sketch, in the model tree or the Sketches tab, and the 3D view shows where it lies: its plane around its shapes, its shapes, and which way an extrude from it would go. You can see where the next step will happen before you choose it.
+
+While drawing, the solid model can be hidden with one click and shown again with the next. The model still follows every change you make in the sketch, so it is up to date when it comes back.
```
