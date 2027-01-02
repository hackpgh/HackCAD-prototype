---
id: R-CAM-035.CR-6
target: R-CAM-035
kind: revision
version: pending
date: 2027-01-02
issue: "#445"
summary: "as built (#445): lines that a scale stretches or that are as wide as the screen says, and a style sheet in another file, refuse a layer of copper; hidden things of DXF files, texts of holes and outline and the colours of DXF copper are named"
from: 8ba43ea4de30
to: 63d62d678fb6
---

## Clauses

@ C11 edit
~ A-CAM-1 MUST name what a layer has and HackCAD does not read as drawn, by kind, count and the place of the first, and MUST refuse a copper layer in which that may be a filled shape, a clip path, a mask, a line of uneven width, a {+line that is stretched by a scale or as wide as the screen says, a style sheet in another file, a +}rule of a style sheet (named by its selector), a colour that it does not know or a path that ends at a [-mistake.-]{+mistake; it MUST name hidden things of a DXF file, and the number of texts that are left out of the holes and the outline, without refusing them.+}
@ C12 edit
~ A-CAM-1 MUST refuse a copper layer with white over copper, however the file writes white, with the place, except a drill mark inside a pad, and MUST name the colours of [-an SVG-]{+a+} copper layer that has more than one, since all count as copper.

## Files

```diff
--- /dev/null
+++ b/TC-10.md
@@ -0,0 +1,13 @@
+---
+id: TC-10
+title: Widths, hidden things and colours that a file does not state plainly
+verifies: [C11, C12]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** copper files with a line that keeps its width on the screen, a line under a scale that differs in X and Y, in SVG and in a DXF block, a style sheet in another file and rules with `!important`; DXF copper with a hidden circle and with two colours, by number, by red, green and blue and by layer; and texts in the files of the holes and the outline.
+
+**When** each is imported beside a pad.
+
+**Then** the first three are refused with their kind, and those of lines with their place; an important rule wins over a later one; the hidden circle is no copper and is named with its place; two colours are named and one colour is not; the texts are counted; a line that is turned or scaled evenly is read as it is drawn.
--- a/prose.md
+++ b/prose.md
@@ -9,4 +9,4 @@
 - The toolpath engine must refuse a depth less than the copper's thickness (0.035 mm by default) or greater than 0.5 mm.
-- The toolpath engine must name what a layer has and HackCAD does not read as drawn, by kind, count and the place of the first, and must refuse a copper layer in which that may be a filled shape, a clip path, a mask, a line of uneven width, a rule of a style sheet (named by its selector), a colour that it does not know or a path that ends at a mistake.
-- The toolpath engine must refuse a copper layer with white over copper, however the file writes white, with the place, except a drill mark inside a pad, and must name the colours of an SVG copper layer that has more than one, since all count as copper.
+- The toolpath engine must name what a layer has and HackCAD does not read as drawn, by kind, count and the place of the first, and must refuse a copper layer in which that may be a filled shape, a clip path, a mask, a line of uneven width, a line that is stretched by a scale or as wide as the screen says, a style sheet in another file, a rule of a style sheet (named by its selector), a colour that it does not know or a path that ends at a mistake. It must name hidden things of a DXF file, and the number of texts that are left out of the holes and the outline, without refusing them.
+- The toolpath engine must refuse a copper layer with white over copper, however the file writes white, with the place, except a drill mark inside a pad, and must name the colours of a copper layer that has more than one, since all count as copper.
 - The toolpath engine must say that it cannot tell which way round the bottom is when the holes fit it both ways or there are none, must say so when none of the holes meets the copper of a side, and must show one side of the copper as seen from above.
@@ -18,3 +18,3 @@
 
-**What a file says and HackCAD does not read.** Copper that is left out is cut away, and copper that is invented joins two nets; neither shows in the paths. So nothing is left out without a word. In DXF, `SOLID` and `TRACE` are read as filled shapes; `HATCH` and every other kind is named. In SVG, a line without length is a dot with the shape of its cap, and what is fully transparent is not there; half transparent shapes count as copper, with a note. White over copper is refused and not taken away. Colours are compared by their value; a gap painted in any other colour than white counts as copper, and the note with the colours is the only sign of it. DXF files get no such note (#445). Which way round a bottom is, is judged by the holes that hit copper; on a board that is the same both ways nothing can be judged, and the member has to compare the picture. The words about dust are general and give no limits, because no source for them was at hand. A copper area can be drawn as its contour with a thin line, and the same lines can be traces. Read wrongly, the area is milled away but for a thin ring, or a ring becomes an area. A line that ends or a filled shape shows that the file draws copper as it is; a file with nothing but closed lines of one thin width shows nothing, so the member is asked (#443). The limit of 0.5 mm is ours. Closed thin lines beside filled shapes or open lines are read as traces without a question.
+**What a file says and HackCAD does not read.** Copper that is left out is cut away, and copper that is invented joins two nets; neither shows in the paths. So nothing is left out without a word. In DXF, `SOLID` and `TRACE` are read as filled shapes; `HATCH` and every other kind is named. In SVG, a line without length is a dot with the shape of its cap, and what is fully transparent is not there; half transparent shapes count as copper, with a note. White over copper is refused and not taken away. Colours are compared by their value; a gap painted in any other colour than white counts as copper, and the note with the colours is the only sign of it. In a DXF file the colour is that of the thing itself, of its layer or of the block around it (#445). What a DXF file hides, by its layer, by itself or on a paper layout, is not copper and is named with its place. Line weights of a DXF file are not read: they are for the print, and a line has the width of its polyline. Which way round a bottom is, is judged by the holes that hit copper; on a board that is the same both ways nothing can be judged, and the member has to compare the picture. The words about dust are general and give no limits, because no source for them was at hand. A copper area can be drawn as its contour with a thin line, and the same lines can be traces. Read wrongly, the area is milled away but for a thin ring, or a ring becomes an area. A line that ends or a filled shape shows that the file draws copper as it is; a file with nothing but closed lines of one thin width shows nothing, so the member is asked (#443). The limit of 0.5 mm is ours. Closed thin lines beside filled shapes or open lines are read as traces without a question.
 
```
