---
id: R-CAM-035.CR-2
target: R-CAM-035
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: What HackCAD does not read in the files of a board is named or refused, and what the member has to check before and after the cut is said (#100)
from: 306e581d9994
to: f1a7b2a50f6b
---

## Clauses

@ meta.constrained_by
- [A-CAM-1, A-XCH-1, A-ELEC-1]
+ [A-CAM-1, A-XCH-1, A-ELEC-1, A-UI-1]
@ meta.design
- [DLG-CAM-07.E1, DLG-CAM-07.E2, DLG-CAM-07.E3, DLG-CAM-07.S1, SCR-CAM-05.E1, SCR-CAM-05.E3, SCR-CAM-05.E4, SCR-CAM-05.S1, SCR-CAM-05.A1]
+ [DLG-CAM-07.E1, DLG-CAM-07.E2, DLG-CAM-07.E3, DLG-CAM-07.E5, DLG-CAM-07.E6, DLG-CAM-07.S1, SCR-CAM-05.E1, SCR-CAM-05.E3, SCR-CAM-05.E4, SCR-CAM-05.E7, SCR-CAM-05.S1, SCR-CAM-05.A1]
@ C11 insert after C10
+ A-CAM-1 MUST name what a layer has and HackCAD does not read as drawn, by kind, count and the place of the first, and MUST refuse a copper layer in which that may be a filled shape, a clip path, a mask or a line of uneven width.
@ C12 insert after C11
+ A-CAM-1 MUST refuse a copper layer with white over copper, with the place, except a drill mark inside a pad.
@ C13 insert after C12
+ A-CAM-1 MUST say that it cannot tell which way round the bottom is when the holes fit it both ways or there are none, and MUST show one side of the copper as seen from above.
@ C14 insert after C13
+ A-CAM-1 MUST warn when Z is not zeroed on the copper that the thickness of the blank has to be measured.
@ C15 insert after C14
+ A-UI-1 MUST say where the job is made and at the isolation that the dust of circuit board is harmful, and at the isolation that the blank has to lie flat, Z has to be zeroed on the copper, the tip has to be the one entered, the nets have to be tested with a meter, and that the files are not compared with the drawing.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Shapes that are not read
+verifies: [C11]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a top layer with a pad and, one at a time, a DXF hatch, a tilted circle, a region, a line of uneven width, an SVG shape with a clip path or a mask, a dimension, and a half transparent shape; and a hole layer with a hatch.
+
+**When** it is imported.
+
+**Then** the first six are refused with the kind, and the hatch with its place at 20, 10 mm; the dimension, the half transparent shape and the hatch among the holes are named in a note.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: White over copper
+verifies: [C12]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a copper plane with a white circle, a white line, a white rectangle or a white disc larger than the pad over it; a white drill mark; and white that lies beside or under copper.
+
+**When** it is imported.
+
+**Then** the first four are refused with their place, and the others are read with all their copper.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: Which way round, and what is left to the member
+verifies: [C13, C15]
+---
+
+**Runner.** GoogleTest (core) and Qt Test (shell)
+
+**Given** a bottom whose two holes fit it both ways, the same with a third hole that fits one way only, and the same without holes; and the panels of an import and of its isolation.
+
+**When** the files are read and the job is made.
+
+**Then** the first and the last say that HackCAD cannot tell, the second does not; the import shows the side with "seen from above" and the words about dust; the isolation names the flat blank, the zero on the copper, the meter, the dust and that the files are not compared with the drawing.
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: Zero on the table
+verifies: [C14]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a board whose Z is zeroed on the table under the blank.
+
+**When** its isolation is worked out.
+
+**Then** it is cut, with a warning to measure the thickness of the blank; with the zero on the copper there is none.
--- a/prose.md
+++ b/prose.md
@@ -9,2 +9,7 @@
 - The toolpath engine must refuse a depth less than the copper's thickness (0.035 mm by default) or greater than 0.5 mm.
+- The toolpath engine must name what a layer has and HackCAD does not read as drawn, by kind, count and the place of the first, and must refuse a copper layer in which that may be a filled shape, a clip path, a mask or a line of uneven width.
+- The toolpath engine must refuse a copper layer with white over copper, with the place, except a drill mark inside a pad.
+- The toolpath engine must say that it cannot tell which way round the bottom is when the holes fit it both ways or there are none, and must show one side of the copper as seen from above.
+- The toolpath engine must warn when Z is not zeroed on the copper that the thickness of the blank has to be measured.
+- The app window must say where the job is made and at the isolation that the dust is harmful, and at the isolation what the calculation does not know: whether the blank is flat, the tip and the zero are right, and the files match the drawing.
 
@@ -12,2 +17,4 @@
 
+**What a file says and HackCAD does not read.** Copper that is left out is cut away, and copper that is invented joins two nets; neither shows in the paths. So nothing is left out without a word. In DXF, `SOLID` and `TRACE` are read as filled shapes; `HATCH` and every other kind is named. In SVG, a line without length is a dot with the shape of its cap, and what is fully transparent is not there; half transparent shapes count as copper, with a note. White over copper is refused and not taken away. Which way round a bottom is, is judged by the holes that hit copper; on a board that is the same both ways nothing can be judged, and the member has to compare the picture. The words about dust are general and give no limits, because no source for them was at hand. An SVG contour that is drawn with a line of 0.1 mm or more is still read as a trace along that line, without a note (#443).
+
 **Verification.** GoogleTest works out widths by formula and floods the copper after the cut to look for connections, also on random copper on both sides, on a raster that shares nothing with the calculation. After isolation, every net is separated from its neighbours in the simulation, or the gap is named.
```
