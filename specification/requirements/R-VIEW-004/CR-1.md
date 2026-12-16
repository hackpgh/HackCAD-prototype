---
id: R-VIEW-004.CR-1
target: R-VIEW-004
kind: correction
version: 0.10.12
date: 2026-12-16
issue: "#36"
summary: "as built (#36): the bottom view has the front at its upper side, dotted outlines and dashed pockets, and no ghosts of an outdated model"
from: 128e46346991
to: 1d0af8c1831d
---

## Clauses

@ C1 edit
~ A-UI-1 MUST show the label "Bottom (flipped on X)" while the view looks along the model's up direction from below, within {+1°, upright and with the front at the upper side, also within +}1°.
@ C3 edit
~ A-UI-1 MUST show "FRONT" and "BACK" at the matching edges of the model in that [-view.-]{+view; when such an edge is out of sight, as near to it as the view has room.+}
@ C4 edit
~ A-REND-1 MUST draw the outlines of features on the top side as faint [-ghosts,-]{+ghosts in dotted lines,+} and hidden pockets as dashed lines, in that view.{+ They come from the model that is shown: while those of a changed model are not found yet, there are none.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-Qt Test, shell (SRC-20#p13, step 11).
+Qt Test, shell, `viewport_bottom_test`: `labelAndMarksOnlyFromBelow`, and the other ways into and out of the view in `everyWayInAndOut`, `theWidgetTiltsItAway` and `withinOneDegree` (SRC-20#p13, step 11).
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,3 +6,3 @@
 
-Qt Test, shell.
+Qt Test, shell, `viewport_bottom_test`: `ghostsOfWhatIsOnTheTop` for the picture, `sketchOnTheBottom` for the sketch. Which edges are ghosts is tested in `scene_tests` (`ghosts_test.cpp`). Until a command makes holes and slots, the sketch is tested with a block that stands on the plate: its ghosted corner, and then its edge projected in the top view.
 
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** Looking from below shows the label "Bottom (flipped on X)". The part is turned over about its X axis: left stays left, and front and back change places. "FRONT" and "BACK" mark the matching edges. The outlines of features on the top show as faint ghosts and hidden pockets as dashed lines, so something underneath can be lined up with them. The ghosts are only for looking; a sketch lines up with them by projecting the wanted edge. All of it disappears when the view turns away.
+
+A view from straight below can be turned about the vertical, and then front and back are no longer at the top and bottom of the picture; therefore the front has to be at the upper side too. A ghost is an edge beside a face that looks up and that the model hides from below. Dashes are for what goes into the top (pockets, slots, blind holes), dots for what stands on it and for steps. The rim of a through hole can be seen through the hole, so it needs no ghost. An edge that is hidden from below cannot be clicked there: it is projected from the top view, and the sketch then snaps to it from below too. Label and marks give way to the controls of the view; in a view too small for them they are left out.
 
@@ -4,2 +6,2 @@
 
-**Verification.** Qt Test on the router table top.
+**Verification.** Qt Test on a plate as in step 11 of the router table top, made with the kernel because no command makes holes or slots yet.
```
