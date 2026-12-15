---
id: SCR-SHELL-06.CR-7
target: SCR-SHELL-06
kind: revision
version: 0.8.0
date: 2026-12-15
issue: "#165"
summary: "the projection icon is a floor grid, with plainer tooltips (SRC-36, #165)"
pins: [definition@0.4.0]
from: d42642671732
to: 486481a6ad95
---

## Clauses

@ meta.source
- [SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-15#p18, SRC-15#p25, SRC-15#p30, SRC-20#p13, SRC-26#p16, SRC-34, SRC-35]
+ [SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-15#p18, SRC-15#p25, SRC-15#p30, SRC-20#p13, SRC-26#p16, SRC-34, SRC-35, SRC-36]
@ E2 edit
~ Projection button, a [-box-]{+floor+} [-drawn-]{+grid whose lines run together+} in [-perspective-]{+the distance while the view is in perspective,+} or [-with-]{+a+} [-parallel-]{+flat,+} [-edges,-]{+even+} [-whichever-]{+grid while it+} is [-on now-]{+orthographic+} | the camera | fourth in E11; tooltip [-"Perspective-]{+"Perspective:+} [-view.-]{+far things look smaller.+} Click for [-orthographic-]{+a flat view+} (O)" or [-"Orthographic-]{+"Flat+} [-view.-]{+view (orthographic): parallel edges stay parallel.+} Click for perspective (O)"

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -13 +13,3 @@
 **One row of icons (SRC-35).** The first build had buttons with words in three rows under the cube: "Show axes", "Pan" and "Orbit", "Perspective". The developer found them overly large and distracting, over the very thing a member looks at. Now four small pictures stand in one row directly under the widget, quiet until they are pointed at, and the words moved into the tooltips. A tooltip says what the button does and names the faster way, so it also teaches the gestures. 24 px is the smallest hit target the accessibility rules allow. The display mode button, which is not built yet, is to join the row as a fifth picture instead of a wide button with the mode's name; that is assumed, not asked.
+
+**The projection icon (SRC-36).** The first picture was a box, seen from the front for perspective and at an angle for orthographic. The developer doubted that members would see what it is for, and the box was easily taken for the view cube's picture on the switch. Of two drawn ideas, a floor grid and one box with two kinds of edges, the developer chose the grid, because the two boxes looked too similar. No picture explains this to a beginner, so the tooltip says in plain words what the member sees now and what a click brings.
```
