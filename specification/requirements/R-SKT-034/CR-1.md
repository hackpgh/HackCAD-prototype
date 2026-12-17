---
id: R-SKT-034.CR-1
target: R-SKT-034
kind: correction
version: 0.10.36
date: 2026-12-17
issue: "#26"
summary: "as built (#26): a group is one radius dimension and equal rules, a chamfer measured on a construction arc; one rule row per group, also for a chamfer; badges only while the shape is selected and no tool is on; colours after A and B; the refusal is said under the field; Own value offered beside Make equal; the panel above the rules"
from: 4653d0d69693
to: 8bfe82adb730
---

## Clauses

@ C1 edit
~ A-SOLV-1 MUST store a corner group as one [-equal-]{+radius+} [-constraint-]{+dimension+} [-over-]{+on one of+} its corners plus [-one-]{+equal rules from that corner to each other one, where the distance of a chamfer is the+} radius [-or-]{+of+} [-chamfer-]{+a+} [-dimension.-]{+construction arc about its corner point.+}
@ C7 edit
~ A-SOLV-1 MUST write a group in the rule list as {+one row, +}"Corners A (top) equal · R = [-r_corner".-]{+r_corner" or "Corners B (bottom) equal · chamfer = 2", in place of the rules that hold its corners.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 
-The shape's width and height do not change when its corners do. In the rule list a group is one line: "Corners A (top) equal · R = r_corner". Each change is one undo step.
+The shape's width and height do not change when its corners do. In the rule list a group is one line: "Corners A (top) equal · R = r_corner", or "· chamfer = 2" for a chamfer; the arcs, tangents and equal rules that hold its corners are not listed apart. A group is kept as one radius dimension and equal rules from its first corner to the others; a chamfer is measured as the radius of a construction arc about its corner point, so that it too has a radius to be equal to. Each change is one undo step.
 
```
