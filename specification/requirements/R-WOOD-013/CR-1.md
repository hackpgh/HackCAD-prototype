---
id: R-WOOD-013.CR-1
target: R-WOOD-013
kind: correction
version: pending
date: 2026-12-27
issue: "#79"
summary: "as built (#79): the turning profile and its 1:1 template"
from: 94af6aaf44a7
to: bcc7d835d569
---

## Clauses

@ C1 edit
~ A-EVAL-1 MUST start a turning profile on a face of a square blank with a fixed centre line along the blank's axis, and on a plane through that [-axis.-]{+axis; it MUST refuse a blank that is not cut from a stock, whose width and thickness differ, or that is turned already, and keep the centre line as long as the sketch is there.+}
@ C5 edit
~ A-EVAL-1 MUST keep the blank's square section above the given station and the revolved shape below it; an empty field turns the [-whole-]{+part+} [-length.-]{+round all over, from where the outline begins to where it ends.+}
@ C6 edit
~ A-UI-1 MUST mark a diameter larger than the blank's side, an outline that crosses the centre line and an open outline, and {+also a curve other than a line or an arc, a square top as long as the blank, and an outline that begins below the square top, and +}disable Revolve leg until they are repaired.
@ C8 insert after C7
+ A-UI-1 MUST ask for the station of a point right after its diameter, and let the member leave it out.
@ C9 insert after C8
+ A-UI-1 MUST open the sketch again from the step of a turned part, where another station of the square top changes the part at once.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -11 +11,3 @@
 **then** the line is 3/4 in from the centre line with a ghost on the other side; the next two states show "The blank is 2 1/4 in" and "Stay on one side of the centre line", with Revolve leg disabled.
+
+Automated: shell test `viewport_turning_test.sizesAndFaultsWhileDrawing`.
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: From the face to the part and back
+verifies: [C1, C5, C8, C9]
+---
+
+Qt Test. Automated: shell test `viewport_turning_test`.
+
+**Given** the blank of TC-1,
+**when** the test takes Sketch ▸ Turning profile from the menu of a long side, gives a point of the outline the diameter 1 1/2, answers the next field with 6, types 5 in Keep square above and presses Revolve leg, then opens the step again and types 5 1/4,
+**then** the point is at 0.75 in from the centre line and 6 in from the top, a turning step is the last one and the model shows again; the second time the same sketch opens and the step has 5 1/4 in.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** Turning profile opens a sketch on a plane through the middle of a square blank, with a fixed centre line. The member draws half the outline; the other half appears as a faint dashed ghost. Dimensions are diameters, measured across the full leg, and stations, measured from the top. Revolve leg turns the outline around the line and keeps only what is inside the blank. With a station in Keep square above, the blank stays square above it and is round below. A diameter larger than the blank, an outline that crosses the line, or one that is not closed is marked, and has to be repaired first. The leg remains a part cut from its blank, so the cut list shows the blank's size.
+
+**As built (#79).** The tool stands in the woodworking toolbar and in the menu of a face of a square blank, under Sketch. Each side of the centre line may be drawn on, as long as the outline stays on one. After a diameter the field on the label asks for its distance from the top; Esc leaves that out. Before the part is turned, the station of the square top is kept with the open sketch only, not in the project. Without a square top the part begins where the outline begins, so an outline that starts 5 in down gives a shorter part. Lines and arcs can be turned, ellipses and splines not yet. A line within 3° of the centre line's direction becomes vertical, as in every sketch (R-SKT-010), so a slight taper is drawn with Alt held; the hint says so. When a turned part has later cuts, they stay in the steps after it.
 
```
