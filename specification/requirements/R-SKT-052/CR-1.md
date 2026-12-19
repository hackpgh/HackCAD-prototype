---
id: R-SKT-052.CR-1
target: R-SKT-052
kind: correction
version: 0.19.3
date: 2026-12-19
issue: "#265"
summary: "as built (#265): TC-2 has a length on the seventh side, as two horizontal rules on sides 1 and 7 of an octagon fight; the prose says where the record is kept, what Width reads, and that rounded corners block a new count"
from: 111645d1cde1
to: c7540bc9a4a5
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,6 +8,6 @@
 
-**Given** an octagon whose centre is fixed to the origin, with a horizontal rule on its first side and on its seventh side.
+**Given** an octagon drawn with its centre on the origin, which holds it there, with a horizontal rule on its first side and a length of 15 mm on its seventh side.
 
-**When** its Sides is set to 6; then to 2, to 65 and to 5.5.
+**When** its Sides is set to 6; then to 2, to 65 and to 5.5; then empty space is clicked.
 
-**Then** the centre rule and the rule on the first side stay, the rule on the seventh side is gone, and "1 rule on the removed sides was removed" stands under the fields; 2, 65 and 5.5 each show "A polygon has 3 to 64 sides" and leave the hexagon unchanged.
+**Then** the centre rule and the rule on the first side stay, the rule on the seventh side is gone, and "1 rule on the removed sides was removed" stands under the fields; 2, 65 and 5.5 each show "A polygon has 3 to 64 sides" and leave the hexagon unchanged; the click hides the section and its line.
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
+**As built (#265).** The polygon's record is kept in the sketch beside its lines (`polygons`: construction circle and count); a recognised polygon from before C1 gets one on its first change. Width is the diameter rule on the construction circle when there is one, and otherwise the circle as drawn. A polygon whose corners are rounded or chamfered keeps its count until its corners are set to Sharp in the Corners panel, which the refusal says. TC-2 has a length on its seventh side, not a second horizontal rule: sides 1 and 7 of an octagon are perpendicular, so two horizontal rules would fight.
+
 **Verification.** Qt Test on an open sketch, reading the entities and rules of the core.
```
