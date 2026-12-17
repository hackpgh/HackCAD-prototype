---
id: R-SKT-033.CR-1
target: R-SKT-033
kind: correction
version: 0.10.34
date: 2026-12-17
issue: "#25"
summary: "as built (#25): the Guided · Standard switch in the hint bar under the view, following guided mode until chosen; the lines in the colour of defined sketch lines at 70 %; labels beside upright lines 4 px clear; the tests in Qt Test on the sketches they build"
from: adb0cbeb626c
to: 130568ce4084
---

## Clauses

@ C4 edit
~ A-UI-1 MUST offer the switch Guided · Standard [-at-]{+in+} the [-bottom-]{+hint+} [-left-]{+bar+} [-of-]{+under+} the [-viewport,-]{+viewport while a sketch is open,+} and apply it {+at once +}to [-every-]{+the+} open sketch [-at-]{+and+} [-once.-]{+to every sketch opened afterwards.+}
@ C7 edit
~ A-UI-1 MUST show the parameter's name {+and value +}on hover in the Standard style.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** a 240 × 105 outline with the top corners at r_corner = 12 and the bottom ones at 30.
+**Given** a 200 × 80 outline with the top corners at r_corner = 12 mm and the bottom ones at 8.
 
@@ -12,2 +12,2 @@
 
-**Then** Guided has the pill "r_corner = R12" with the letter A, one "= A" tag, "R30" with the letter B, and one "= B" tag; Standard has "2X R12", "2X R30" and no tags.
+**Then** Guided has the pill "r_corner = R12 mm" with the letter A at its arc's centre, one "= A" tag, "R8" with the letter B, and one "= B" tag; Standard has "2X R12", "2X R8" and no tags.
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** the same sketch and a second open sketch.
+**Given** the same sketch, and a second sketch opened afterwards.
 
@@ -12,2 +12,2 @@
 
-**Then** every dimension line, arrow and leader has the same end points as before, and the second sketch has changed style as well.
+**Then** every dimension line, arrow and leader has the same end points as before, the project has not changed, and the second sketch opens in the new style; the switch is no taller than 28 px and is hidden when no sketch is open.
--- a/TC-4.md
+++ b/TC-4.md
@@ -12,2 +12,2 @@
 
-**Then** the R8 pill and all three tags have the highlight state; then the tooltip reads "r_side = 8 mm".
+**Then** the R8 pill and all three tags have the highlight state; then the tooltip reads "r_side = R8 mm".
--- a/TC-5.md
+++ b/TC-5.md
@@ -6,3 +6,3 @@
 
-Framework: GoogleTest.
+Framework: Qt Test.
 
@@ -10,4 +10,4 @@
 
-**When** the label set for an export is requested.
+**When** the label set for a drawing or an export is requested.
 
-**Then** it equals the Standard set of the first test.
+**Then** it equals the Standard set of the first test, and the member's style stays Guided.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-The Dimensions switch is at the bottom left of the viewport. The choice belongs to the member, not to the project. It starts as Guided when guided mode is on and as Standard when it is off. Hovering an = A tag, or the dimension itself, lights up the whole group. Drawings and exports always use Standard.
+The Dimensions switch is a small Guided · Standard pair in the hint bar under the viewport, after the switch of the marks, shown while a sketch is open. One sketch is open at a time; the choice applies to it at once and to every sketch opened afterwards. The choice belongs to the member, not to the project. It starts as Guided when guided mode is on and as Standard when it is off, and follows guided mode until the member chooses. Hovering an = A tag, or the dimension itself, lights up the whole group. Drawings and exports always use Standard.
 
@@ -12,2 +12,2 @@
 - TC-4 (Qt Test): Hover.
-- TC-5 (GoogleTest): Exports are Standard.
+- TC-5 (Qt Test): Exports are Standard.
```
