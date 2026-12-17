---
id: R-SKT-032.CR-1
target: R-SKT-032
kind: correction
version: 0.10.34
date: 2026-12-17
issue: "#25"
summary: "as built (#25): the Guided · Standard switch in the hint bar under the view, following guided mode until chosen; the lines in the colour of defined sketch lines at 70 %; labels beside upright lines 4 px clear; the tests in Qt Test on the sketches they build"
from: afcd8c64b0ce
to: de55f7e3b321
---

## Clauses

@ C4 edit
~ A-REND-1 MUST write all text horizontally, breaking the dimension line, or beside the line for a vertical [-dimension.-]{+dimension, 4 px clear of it.+}
@ C9 edit
~ A-REND-1 MUST draw dimension lines 1 px wide in [-slate,-]{+the colour of the sketch's defined lines at 70 % opacity,+} thinner than the sketch's own lines, and 12 px text on a [-halo.-]{+white halo in the Standard style.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,5 +6,5 @@
 
-Framework: GoogleTest.
+Framework: Qt Test.
 
-**Given** a 240 × 105 outline at 2 px per mm, with widths of 60, 120 and 240 below it and one gap of 10 mm.
+**Given** two 60 mm lines end to end and a width of 120 mm over both, below them, and one line of 8 mm (32 px) elsewhere.
 
@@ -12,2 +12,2 @@
 
-**Then** the dimension lines are 28, 50 and 72 px from the outline in that order, each extension line starts 3 px from its point and ends 6 px past its line, and the 10 mm gap has its arrows outside.
+**Then** the two 60 mm dimension lines are 28 px from the outline and the 120 mm one 50 px, each extension line starts 3 px from its point and ends 6 px past its line, and the 8 mm line has its arrows outside, pointing in.
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,3 +6,3 @@
 
-Framework: GoogleTest.
+Framework: Qt Test.
 
@@ -12,2 +12,2 @@
 
-**Then** all three texts have an angle of 0; the first breaks its line and the second stands beside it.
+**Then** all three texts have an angle of 0; the first breaks its line and the second stands beside it, 4 px clear of it.
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,5 +6,5 @@
 
-Framework: GoogleTest.
+Framework: Qt Test.
 
-**Given** a rounded corner R12, a Ø22 hole and a 105° corner.
+**Given** a quarter arc R20, a Ø30 circle and a 60° corner.
 
@@ -12,2 +12,2 @@
 
-**Then** the radius has a centre mark, two dashed lines that end at the two tangent points, and a label outside the outline; the diameter's leader passes through the centre; the angle's label box lies in the corner and crosses neither line.
+**Then** the radius has a centre mark, two dashed lines from the centre that end at the two ends of the arc, and a label outside the outline; the diameter's leader passes through the centre; the angle's label box lies in the corner and crosses neither line.
--- a/TC-4.md
+++ b/TC-4.md
@@ -6,5 +6,5 @@
 
-Framework: GoogleTest.
+Framework: Qt Test.
 
-**Given** the handheld case sketch with twenty dimensions and four equal R12 corners, at zooms of 50, 100 and 400%.
+**Given** a handheld case drawn in the test (outline, screen, four buttons, a port and two screw holes) with twenty dimensions and four equal R12 corners, at zooms of 50, 100 and 400%.
 
@@ -12,2 +12,2 @@
 
-**Then** no two label boxes meet, none meets the outline, and there is one R12.
+**Then** no two label boxes meet, none covers the outline (touching it at the edge of its box is allowed), and there is one R12.
--- a/prose.md
+++ b/prose.md
@@ -7,5 +7,5 @@
 
-Text is always horizontal. No label covers the shape or another label. Equal corners or holes are dimensioned once. A label dragged elsewhere stays there.
+Text is always horizontal; beside an upright dimension line it stands 4 px clear of it. No label covers the shape or another label. Equal corners or holes are dimensioned once. A label dragged elsewhere stays there.
 
-The exact distances are assumed, at 100% scale: 3 px clear, 6 px past, the first line 28 px out, the next ones 22 px apart, and arrows outside below 40 px. The 12 px text on a halo is from SRC-16.
+The exact distances are assumed, at 100% scale: 3 px clear, 6 px past, the first line 28 px out, the next ones 22 px apart, and arrows outside below 40 px. The 12 px text on a halo is from SRC-16. As built (#25), the lines take the colour of the sketch's defined lines at 70 % opacity, a slate in the light theme; Standard text stands on a 3 px white halo, and Guided keeps its pills (R-SKT-033).
 
@@ -15,6 +15,6 @@
 
-- TC-1 (GoogleTest): Tiers and extension lines.
-- TC-2 (GoogleTest): Text direction.
-- TC-3 (GoogleTest): Radius, diameter and angle.
-- TC-4 (GoogleTest): No overlaps.
+- TC-1 (Qt Test): Tiers and extension lines.
+- TC-2 (Qt Test): Text direction.
+- TC-3 (Qt Test): Radius, diameter and angle.
+- TC-4 (Qt Test): No overlaps.
 - TC-5 (Qt Test): Quiet lines, and a moved label.
```
