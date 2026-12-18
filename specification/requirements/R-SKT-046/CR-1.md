---
id: R-SKT-046.CR-1
target: R-SKT-046
kind: correction
version: 0.12.3
date: 2026-12-18
issue: "#228"
summary: "as built (#228): a closed curve counts by its widest extent on screen, a taken-over shape's mark by that shape, a rule that ties no curve does not give way by C1; TC-3, TC-5 and V1 start where every mark is drawn (5 px/mm for the test sketch) and TC-5 checks the count of one"
from: 26810b6f5a89
to: ca2eccf0514d
---

## Clauses

@ C1 edit
~ A-REND-1 MUST leave out the glyph of a rule while the shortest curve the rule ties is shorter than 36 px on screen at 100 % interface scale, growing with the scale, where a point counts as the shortest curve that ends at [-it.-]{+it, a closed curve (a circle, an ellipse, a closed outline) by its widest extent on screen, and the mark of a shape taken over from elsewhere by that shape; a rule that ties no curve is not left out by C1.+}
@ V1 edit
~ A sketch of 40 rules is zoomed out from [-1:1-]{+where every mark is drawn+} until it is about 150 px across and in again; at each step the drawn marks are counted and checked for overlaps, and the rules are compared with those before.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,6 +8,6 @@
 
-**Given** a sketch of 40 rules zoomed out until it is about 150 px across.
+**Given** a sketch of 40 rules: five rectangles of 60 × 40, 40 × 26, 30 × 20, 20 × 13 and 12 × 8 mm in a row 186 mm long, each with its four corners joined and its sides level or upright, the left sides of the first two measured by a length instead; zoomed from 5 px/mm, where its shortest side is 40 px and every mark is drawn, out in steps until it is about 150 px across, and in again.
 
-**When** the view is drawn.
+**When** the view is drawn at each step.
 
-**Then** no two drawn glyph boxes overlap, no glyph box overlaps a drawn dimension label, and every glyph that is drawn lies within two glyph boxes of its geometry.
+**Then** no two drawn glyph boxes overlap, no glyph box overlaps a drawn dimension label, and every glyph that is drawn lies within two glyph boxes of its geometry; the glyphs and sizes drawn and the marks counted as left out make 40 at each step; zoomed in again, every glyph is back, and the rules are those of before.
--- a/TC-5.md
+++ b/TC-5.md
@@ -10,4 +10,4 @@
 
-**When** it is zoomed out as there, then back to 1:1.
+**When** it is zoomed out as there, then back to where every mark is drawn; then a sketch with a single rule on a 5 mm line is opened at 4 px/mm.
 
-**Then** zoomed out, the hint bar reads "N marks hidden at this zoom" with N the number of marks the filter shows but the view leaves out, and its tooltip is "Zoom in to see them, or select a shape to see its marks"; at 1:1 the text is gone; the saved file, the rules, the hidden glyph and the filter are the same as before.
+**Then** zoomed out, the hint bar reads "N marks hidden at this zoom" with N the number of marks the filter shows but the view leaves out, and its tooltip is "Zoom in to see them, or select a shape to see its marks"; zoomed in the text is gone; the saved file, the rules, the hidden glyph and the filter are the same as before; the sketch with one rule reads "1 mark hidden at this zoom".
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** When a sketch is zoomed out, its marks give way rather than pile up. A rule's glyph is left out while the shortest curve it ties is under 36 px on screen, and a dimension while what it measures is under 24 px. They come back at 40 px and 28 px, a little later than they went, so a mark at the edge does not flicker while zooming. No glyph is drawn over another glyph or a label; one that finds no free place near its geometry is left out. The marks of a conflict, and those of the shapes the member selects or points at, always stay. The hint bar says how many marks are left out.
+**Requirement.** When a sketch is zoomed out, its marks give way rather than pile up. A rule's glyph is left out while the shortest curve it ties is under 36 px on screen (a circle counts by its diameter), and a dimension while what it measures is under 24 px. They come back at 40 px and 28 px, a little later than they went, so a mark at the edge does not flicker while zooming. No glyph is drawn over another glyph or a label; one that finds no free place near its geometry is left out. The marks of a conflict, and those of the shapes the member selects or points at, always stay. The hint bar says how many marks are left out.
 
@@ -6,3 +6,3 @@
 
-**Verification.** A sketch of 40 rules is zoomed out from 1:1 until it is about 150 px across and in again; at each step the drawn marks are counted and checked for overlaps, and the rules are compared with those before.
+**Verification.** A sketch of 40 rules is zoomed out from where every mark is drawn until it is about 150 px across and in again; at each step the drawn marks are counted and checked for overlaps, and the rules are compared with those before.
 
```
