---
id: F-VIEW-1.CR-7
target: F-VIEW-1
kind: additive
version: 0.10.0
date: 2026-12-19
issue: "#271"
summary: "SRC-42 (#271, #272): the chosen step comes to the middle of the view, never closer; on demand and can be turned off (C12, C13, AC17-AC19, UC-4)"
from: 1ab1427687ab
to: ee014d2bf8cf
---

## Clauses

@ meta.source
- [SRC-41, SRC-38, SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13, SRC-34, SRC-35, SRC-36]
+ [SRC-42, SRC-41, SRC-38, SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13, SRC-34, SRC-35, SRC-36]
@ C12 insert after C10
+ When the member moves to another step of a part's history, the view brings what that step drew or changed to its middle with a short, smooth move, keeping the direction it looks from and never coming closer by itself, so that stepping through a part never leaves the part at the edge of the view (SRC-42). Must.
@ C13 insert after C12
+ The member can bring the chosen step, or what is selected, to the middle of the view at any time, and can turn the automatic move of C12 off (SRC-42). Should.
@ AC17 insert after AC15
+ With the view turned and zoomed by the member, choosing step 3 and then step 4 of a part in its history ends each time with the middle of what the step drew or changed within 2 px of the middle of the 3D view, looked at from the same direction and from no closer than before, the move over within 300 ms, or at once when the system asks for less motion (SRC-42) (UC-4).
@ AC18 insert after AC17
+ Choosing a step whose shape is already near the middle of the view (its middle within 15 % of the view's width and height of the view's middle) and inside the view with a margin of 7.5 % of its smaller side leaves the view where it is; a step whose shape does not fit within that margin makes the view move back just far enough for it to fit (SRC-42) (UC-4).
@ AC19 insert after AC18
+ One key brings the chosen step into view in the same way at any time, even when it is already near the middle; with the automatic move turned off, choosing a step leaves the view where it is, and that choice holds in every project the member opens (SRC-42) (UC-4).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -13 +13,3 @@
 **Drag to orbit, sideways to pan (SRC-41).** Testers expected a plain drag on the view to turn it and Option + drag to move it, as in other 3D tools, and a sideways two-finger drag on a trackpad to move the view while up and down zooms. The selection box, which a plain drag drew before, moves to Shift + drag. The developer chose to try this and decide further with testers' feedback, so the box gesture is provisional.
+
+**The chosen step comes to the middle (SRC-42).** Stepping back and forth through a part's history changed the shape under a camera that stayed where it was, so the step a member had just chosen could end up at the edge of the view. Now the view glides to what the chosen step drew or changed: a sketch's curves, the faces a feature made or changed. It keeps the direction the member chose and never comes closer by itself, because a sudden zoom is as disorienting as a part at the edge; it moves back only when the step does not fit, and does not move at all when the step is already near the middle, so that small steps do not make the view twitch. The same move is one key away at any time. Like the other newcomer aids it is on at first and can be turned off.
--- /dev/null
+++ b/usecases/UC-4.md
@@ -0,0 +1,10 @@
+---
+id: UC-4
+title: Step through a part's history
+---
+
+**Actor:** Member checking or changing how a part was built, such as a woodworker going back to the second extrude of a board. **Precondition:** A project with a part of several steps is open, and the member has turned and zoomed the view to their liking.
+
+**Goal:** Go from one step of the part to another and see, each time, what that step drew or changed, without hunting for it in the view or losing the angle they chose.
+
+**Outcome:** What the chosen step drew or changed is in the middle of the view, seen from the same direction, and no part of it is cut off by the edge of the view.
```
