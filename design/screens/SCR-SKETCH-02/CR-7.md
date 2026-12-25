---
id: SCR-SKETCH-02.CR-7
target: SCR-SKETCH-02
kind: revision
version: pending
date: 2026-12-25
issue: 338
summary: "The Polygon section has the angle and a Turn button: E8, S8, I7 (#338)"
pins: [definition@0.11.2]
from: 9e25a1348a04
to: ffe830a60b67
---

## Clauses

@ meta.satisfies
- [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6, F-SKT-3.AC8, F-APP-6.AC3, F-SKT-2.AC8, F-SKT-10.AC4, F-SKT-10.AC5]
+ [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6, F-SKT-3.AC8, F-APP-6.AC3, F-SKT-2.AC8, F-SKT-2.AC10, F-SKT-10.AC4, F-SKT-10.AC5]
@ meta.source
- [SRC-41, SRC-38, SRC-15#p40, SRC-18#p7]
+ [SRC-44, SRC-41, SRC-38, SRC-15#p40, SRC-18#p7]
@ E8 edit
~ Polygon section | the selected polygon's number of [-sides-]{+sides, width+} and [-width-]{+angle+} | between E7 and E1, only while one polygon is selected (a side, or all of its sides) and no tool is on: heading "Polygon", then "Sides" (3 to 64, with − and + buttons) [-and -]"Width" (corner to corner, a number, a parameter or a formula as SCR-PARAM-02 takes it) [-(I4)-]{+and "Angle" (of its first corner, from the sketch's x axis, anticlockwise, taken in the same way), with the button "Turn" after it (I4, I7)+}
@ S8 insert after S7
+ state angle held: a rule such as "Bottom edge is horizontal" already sets which way the polygon points → Angle shows the angle in grey and takes no typing, Turn is grey, and a line under them names the rule: "Held by: Bottom edge is horizontal"; removing that rule makes both available
@ I7 insert after I6
+ in E8, Enter or leaving Angle turns the polygon at once about its centre to the angle typed, keeping its centre, width and sides, as one undo step, and the angle is then a size that holds it, listed among its rules; Turn turns it by half the angle between two corners, 30° for a hexagon, which changes a corner at the top into a flat side; Turn polygon… in the right-click menu of a polygon's side selects the polygon and puts the cursor in Angle

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -26,2 +26,3 @@
     HStack(spacing: 6) { Label("Width").frame(width: 50); LineEdit("40") }
+    HStack(spacing: 6) { Label("Angle").frame(width: 50); LineEdit("30°").frame(width: 80); PushButton("Turn") }
   }
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **References.** A sketch shown as a reference is not one of the open sketch's own shapes, so it has no group among the rules. It is listed above them by name, because a hidden reference has nothing left in the canvas to click, and a reference whose source was deleted has to say so somewhere.
+
+**The angle of a polygon (SRC-44).** Which way a polygon points could be chosen only with the click that drew it. The Polygon section now has the angle too, and a button for the change that is wanted most: from a corner on top to a flat side on top. Where a rule already holds the direction, the section says which one, instead of making two rules that fight.
```
