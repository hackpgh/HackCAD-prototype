---
id: R-VIEW-016.CR-1
target: R-VIEW-016
kind: correction
version: 0.14.6
date: 2026-12-18
issue: "#242"
summary: "as built (#242): the grid square is about the nearest crossing, rounded up to whole steps, and fades in four bands; the axis lines fade with it; the tests are named"
from: 3383e11a3b59
to: 1538b7014e50
---

## Clauses

@ C2 edit
~ A-REND-1 MUST draw the grid's line along the X axis in the axis red and its line along the Y axis in the axis green, each at 50 % [-opacity.-]{+opacity, fading with the rest of the grid over its outer quarter.+}
@ C4 edit
~ A-REND-1 MUST draw the grid over a square [-about-]{+of+} [-that-]{+at+} [-point of-]{+least+} 1.5 times the view's [-diagonal,-]{+diagonal about the grid crossing nearest that point, rounded up to whole steps,+} fading from full strength to {+nearly +}nothing{+ in four bands+} over its outer quarter.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** the view has a grid layer whose lines lie in z = 0 and pass through the origin, depth-tested, 1 px wide in the theme's grid colour, the line along X in the axis red and the one along Y in the axis green at 50 % opacity; where the board lies over the grid, the board is drawn and the grid is not; orbiting stays at 60 frames per second on the hardware floor.
+
+Test: `viewport_grid_test` `onTheGroundBehindTheBoard` (also at 200 %); the frame rate is held by the grid's share of a picture, a median under 4 ms.
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** neighbouring lines are at least 20 px apart in every case and the step is the smallest unit step that allows it; the status bar reads "in · 1/32 · grid 1/4 in" or the step chosen, and "mm · 0.01 · grid 10 mm" or the step chosen, and changes with the zoom; the grid covers 1.5 times the view's diagonal about the view's centre on the plane and fades over its outer quarter.
+
+Test: `viewport_grid_test` `stepsThatStayApart` (also at 200 %); the status bar text alone, `status_bar_test` `theStepOfTheGrid`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -13 +13,3 @@
 **Then** no grid is drawn in the front view; at 7° it is drawn faded; while the sketch is open only the sketch's own grid is drawn; after Finish sketch the ground grid is back.
+
+Test: `viewport_grid_test` `outOfSightNearThePlaneAndInASketch`; the sketch is opened on the Top plane rather than on the board's face.
--- a/TC-4.md
+++ b/TC-4.md
@@ -13 +13,3 @@
 **Then** after the first choice no grid is drawn and the status bar shows no grid step; after the restart in the other project the item is unchecked and no grid is drawn, and the project file has no grid setting; after the second choice the grid is drawn again.
+
+Test: `viewport_grid_test` `turnedOffForTheMember`; the restart is a second window on the same member settings.
```
