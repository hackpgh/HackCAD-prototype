---
id: R-CAM-035.CR-5
target: R-CAM-035
kind: revision
version: pending
date: 2027-01-02
issue: "#443"
summary: "as built (#443): copper that is drawn with nothing but closed lines is named with its width and place; when all lines have one width of up to 0.5 mm the member chooses whether they are traces or the edges of copper"
from: 0a3bc013ca40
to: 8ba43ea4de30
---

## Clauses

@ C16 insert after C15
+ A-CAM-1 MUST say how it reads the lines of a copper layer that holds nothing but closed lines of 0.1 mm or more, with their width and the place of the first, as traces unless the member chooses edges, and MUST NOT make a job while all of them have one width of up to 0.5 mm and the member has not chosen whether they are traces or the edges of copper; rings around holes whose copper reaches the hole are pads, and nothing is asked about them.

## Files

```diff
--- /dev/null
+++ b/TC-9.md
@@ -0,0 +1,13 @@
+---
+id: TC-9
+title: Copper of closed lines alone
+verifies: [C16]
+---
+
+**Runner.** GoogleTest (core) and Qt Test (shell)
+
+**Given** copper files with nothing but closed lines of 0.15 mm, as SVG paths, as single lines that meet and as a DXF polyline, on the top and on the bottom; the same lines with an open line, with a filled pad, with a width of 1 mm and of 0.05 mm; and rings of pads around holes.
+
+**When** each is imported, without a choice and as traces or edges.
+
+**Then** closed lines of 0.15 mm make no job until one is chosen, and the finding names their width and a place; as traces the lines are copper and the inside is free, as edges the inside is copper up to the middle of the line; lines of 1 mm are traces with a note; the others are read as before and ask nothing.
--- a/prose.md
+++ b/prose.md
@@ -14,2 +14,3 @@
 - The app window must say where the job is made and at the isolation that the dust is harmful, and at the isolation what the calculation does not know: whether the blank is flat, the tip and the zero are right, and the files match the drawing.
+- The toolpath engine must say how it reads the lines of a copper layer that holds nothing but closed lines of 0.1 mm or more, with their width and the place of the first, as traces unless the member chooses edges. It must not make a job while all of them have one width of up to 0.5 mm and the member has not chosen whether they are traces or the edges of copper. Rings around holes whose copper reaches the hole are pads, and nothing is asked about them.
 
@@ -17,3 +18,3 @@
 
-**What a file says and HackCAD does not read.** Copper that is left out is cut away, and copper that is invented joins two nets; neither shows in the paths. So nothing is left out without a word. In DXF, `SOLID` and `TRACE` are read as filled shapes; `HATCH` and every other kind is named. In SVG, a line without length is a dot with the shape of its cap, and what is fully transparent is not there; half transparent shapes count as copper, with a note. White over copper is refused and not taken away. Colours are compared by their value; a gap painted in any other colour than white counts as copper, and the note with the colours is the only sign of it. DXF files get no such note (#445). Which way round a bottom is, is judged by the holes that hit copper; on a board that is the same both ways nothing can be judged, and the member has to compare the picture. The words about dust are general and give no limits, because no source for them was at hand. An SVG contour that is drawn with a line of 0.1 mm or more is still read as a trace along that line, without a note (#443).
+**What a file says and HackCAD does not read.** Copper that is left out is cut away, and copper that is invented joins two nets; neither shows in the paths. So nothing is left out without a word. In DXF, `SOLID` and `TRACE` are read as filled shapes; `HATCH` and every other kind is named. In SVG, a line without length is a dot with the shape of its cap, and what is fully transparent is not there; half transparent shapes count as copper, with a note. White over copper is refused and not taken away. Colours are compared by their value; a gap painted in any other colour than white counts as copper, and the note with the colours is the only sign of it. DXF files get no such note (#445). Which way round a bottom is, is judged by the holes that hit copper; on a board that is the same both ways nothing can be judged, and the member has to compare the picture. The words about dust are general and give no limits, because no source for them was at hand. A copper area can be drawn as its contour with a thin line, and the same lines can be traces. Read wrongly, the area is milled away but for a thin ring, or a ring becomes an area. A line that ends or a filled shape shows that the file draws copper as it is; a file with nothing but closed lines of one thin width shows nothing, so the member is asked (#443). The limit of 0.5 mm is ours. Closed thin lines beside filled shapes or open lines are read as traces without a question.
 
```
