---
id: R-CAM-035.CR-3
target: R-CAM-035
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: "as built (#100), second review: white is compared by value, several colours are named, style rules and damaged paths refuse a copper layer, a side that no hole meets is said"
from: f1a7b2a50f6b
to: 62f2e8ad446d
---

## Clauses

@ C11 edit
~ A-CAM-1 MUST name what a layer has and HackCAD does not read as drawn, by kind, count and the place of the first, and MUST refuse a copper layer in which that may be a filled shape, a clip path, a [-mask or-]{+mask,+} a line of uneven [-width.-]{+width, a rule of a style sheet (named by its selector), a colour that it does not know or a path that ends at a mistake.+}
@ C12 edit
~ A-CAM-1 MUST refuse a copper layer with white over copper, {+however the file writes white, +}with the place, except a drill mark inside a [-pad.-]{+pad, and MUST name the colours of an SVG copper layer that has more than one, since all count as copper.+}
@ C13 edit
~ A-CAM-1 MUST say that it cannot tell which way round the bottom is when the holes fit it both ways or there are none, {+MUST say so when none of the holes meets the copper of a side, +}and MUST show one side of the copper as seen from above.

## Files

```diff
--- a/TC-5.md
+++ b/TC-5.md
@@ -8,3 +8,3 @@
 
-**Given** a top layer with a pad and, one at a time, a DXF hatch, a tilted circle, a region, a line of uneven width, an SVG shape with a clip path or a mask, a dimension, and a half transparent shape; and a hole layer with a hatch.
+**Given** a top layer with a pad and, one at a time, a DXF hatch, a tilted circle, a region, a line of uneven width, an SVG shape with a clip path or a mask, a dimension, and a half transparent shape; the style rule `g path{fill:none;...}`, a path that ends at a mistake and the colour `var(--gap)`; and a hole layer with a hatch, the rule and the path.
 
@@ -12,2 +12,2 @@
 
-**Then** the first six are refused with the kind, and the hatch with its place at 20, 10 mm; the dimension, the half transparent shape and the hatch among the holes are named in a note.
+**Then** the first six are refused with the kind, and the hatch with its place at 20, 10 mm; so are the rule with its selector, the path and the colour; the dimension, the half transparent shape and what is among the holes are named in a note.
--- a/TC-6.md
+++ b/TC-6.md
@@ -8,3 +8,3 @@
 
-**Given** a copper plane with a white circle, a white line, a white rectangle or a white disc larger than the pad over it; a white drill mark; and white that lies beside or under copper.
+**Given** a copper plane with a white circle, a white line, a white rectangle or a white disc larger than the pad over it; a white drill mark; white that lies beside or under copper; white as `White`, `#FFFfff`, `#ffffffff`, `rgba(255,255,255,1)` and `rgb(255 255 255)`; and copper in two colours, or in one colour with two spellings.
 
@@ -12,2 +12,2 @@
 
-**Then** the first four are refused with their place, and the others are read with all their copper.
+**Then** the first four are refused with their place, and so is white in each spelling; the others are read with all their copper, and only the one with two colours names them.
--- a/TC-7.md
+++ b/TC-7.md
@@ -8,3 +8,3 @@
 
-**Given** a bottom whose two holes fit it both ways, the same with a third hole that fits one way only, and the same without holes; and the panels of an import and of its isolation.
+**Given** a bottom whose two holes fit it both ways, the same with a third hole that fits one way only, the same without holes, and a bottom that none of two holes meets while the top has copper at both; and the panels of an import and of its isolation.
 
@@ -12,2 +12,2 @@
 
-**Then** the first and the last say that HackCAD cannot tell, the second does not; the import shows the side with "seen from above" and the words about dust; the isolation names the flat blank, the zero on the copper, the meter, the dust and that the files are not compared with the drawing.
+**Then** the first and the third say that HackCAD cannot tell, the second does not; the fourth says that none of the 2 holes is at the bottom copper and to look whether all files belong to the same board; the import shows the side with "seen from above" and the words about dust; the isolation names the flat blank, the zero on the copper, the meter, the dust and that the files are not compared with the drawing.
--- a/prose.md
+++ b/prose.md
@@ -9,5 +9,5 @@
 - The toolpath engine must refuse a depth less than the copper's thickness (0.035 mm by default) or greater than 0.5 mm.
-- The toolpath engine must name what a layer has and HackCAD does not read as drawn, by kind, count and the place of the first, and must refuse a copper layer in which that may be a filled shape, a clip path, a mask or a line of uneven width.
-- The toolpath engine must refuse a copper layer with white over copper, with the place, except a drill mark inside a pad.
-- The toolpath engine must say that it cannot tell which way round the bottom is when the holes fit it both ways or there are none, and must show one side of the copper as seen from above.
+- The toolpath engine must name what a layer has and HackCAD does not read as drawn, by kind, count and the place of the first, and must refuse a copper layer in which that may be a filled shape, a clip path, a mask, a line of uneven width, a rule of a style sheet (named by its selector), a colour that it does not know or a path that ends at a mistake.
+- The toolpath engine must refuse a copper layer with white over copper, however the file writes white, with the place, except a drill mark inside a pad, and must name the colours of an SVG copper layer that has more than one, since all count as copper.
+- The toolpath engine must say that it cannot tell which way round the bottom is when the holes fit it both ways or there are none, must say so when none of the holes meets the copper of a side, and must show one side of the copper as seen from above.
 - The toolpath engine must warn when Z is not zeroed on the copper that the thickness of the blank has to be measured.
@@ -17,3 +17,3 @@
 
-**What a file says and HackCAD does not read.** Copper that is left out is cut away, and copper that is invented joins two nets; neither shows in the paths. So nothing is left out without a word. In DXF, `SOLID` and `TRACE` are read as filled shapes; `HATCH` and every other kind is named. In SVG, a line without length is a dot with the shape of its cap, and what is fully transparent is not there; half transparent shapes count as copper, with a note. White over copper is refused and not taken away. Which way round a bottom is, is judged by the holes that hit copper; on a board that is the same both ways nothing can be judged, and the member has to compare the picture. The words about dust are general and give no limits, because no source for them was at hand. An SVG contour that is drawn with a line of 0.1 mm or more is still read as a trace along that line, without a note (#443).
+**What a file says and HackCAD does not read.** Copper that is left out is cut away, and copper that is invented joins two nets; neither shows in the paths. So nothing is left out without a word. In DXF, `SOLID` and `TRACE` are read as filled shapes; `HATCH` and every other kind is named. In SVG, a line without length is a dot with the shape of its cap, and what is fully transparent is not there; half transparent shapes count as copper, with a note. White over copper is refused and not taken away. Colours are compared by their value; a gap painted in any other colour than white counts as copper, and the note with the colours is the only sign of it. DXF files get no such note (#445). Which way round a bottom is, is judged by the holes that hit copper; on a board that is the same both ways nothing can be judged, and the member has to compare the picture. The words about dust are general and give no limits, because no source for them was at hand. An SVG contour that is drawn with a line of 0.1 mm or more is still read as a trace along that line, without a note (#443).
 
```
