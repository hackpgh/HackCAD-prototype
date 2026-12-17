---
id: R-SKT-035.CR-1
target: R-SKT-035
kind: correction
version: 0.10.36
date: 2026-12-17
issue: "#26"
summary: "as built (#26): a group is one radius dimension and equal rules, a chamfer measured on a construction arc; one rule row per group, also for a chamfer; badges only while the shape is selected and no tool is on; colours after A and B; the refusal is said under the field; Own value offered beside Make equal; the panel above the rules"
from: 4242dbc36dbc
to: f7d86f9d9619
---

## Clauses

@ C2 edit
~ A-UI-1 MUST draw in the panel a map of the shape with one button per corner, showing its group's letter and colour, and the same letters as badges [-on-]{+beside+} the corners in the [-viewport.-]{+viewport while the shape is selected and no tool is active.+}
@ C7 edit
~ A-UI-1 MUST colour group A blue and group B green, {+further groups orange, purple, brown and dark red in turn, +}and show the letter wherever the colour appears.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,3 +8,3 @@
 
-**Given** groups A (r_corner = 12) and B (30).
+**Given** groups A (r_corner = 12 mm) and B (r_grip = 30 mm).
 
@@ -12,2 +12,2 @@
 
-**Then** A is blue and B green, each with its letter; there is one "r_corner = R12" and one "= A" tag, one "R30" and one "= B" tag.
+**Then** A is blue and B green, each with its letter; there is one "r_corner = R12 mm" and one "= A" tag, one "r_grip = R30 mm" and one "= B" tag; the top left button reads "Top left corner, group A, 12 mm".
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Selecting a closed shape opens the Corners panel. It shows a small map of the shape with one button per corner, carrying the letter and colour of its group: A is blue and B is green. The corners in the viewport carry the same letters, and everything below works on both.
+**Requirement.** Selecting a closed shape opens the Corners panel. It shows a small map of the shape with one button per corner, carrying the letter and colour of its group: A is blue and B is green, and further groups are orange, purple, brown and dark red. While the shape is selected and no tool is active, the corners in the viewport carry the same letters as small badges just outside them, and everything below works on both. The panel stands in the Properties above the rules.
 
```
