---
id: R-VIEW-012.CR-1
target: R-VIEW-012
kind: correction
version: 0.14.2
date: 2026-12-18
issue: "#144"
summary: "as built (#144): TC-5 measures the rim of a cut 8 mm hole and deletes the cut, as HackCAD has no fillet yet; the test is named"
from: 0e90087d6f24
to: 85d8dc2ceb65
---

## Clauses

@ C1 edit
~ A-UI-1 MUST start Measure from the toolbar, from View ▸ Measure, from command search and with [-Shift+M,-]{+Shift+M outside a sketch (inside one Shift+M is Midpoint, as UXR-SHELL-003 C2 leaves the keys there to the sketch),+} in the Model and Assembly workspaces and while a sketch is open.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -11 +11,3 @@
 **Then** the panel first shows "Diameter 8 mm" and radius 4 mm; then "Distance 45.83 mm" with 40, 20 and 10 mm along X, Y and Z, and a grey line with a label between the corners. A further click on an edge shows only that edge's length. Each of the other three ways to start opens the same panel.
+
+Test: `viewport_measure_test` `aHoleAndTwoCorners` and `everyWayInOpensIt`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -11 +11,3 @@
 **Then** the panel shows 1.000 in, as a dimension between the same faces would, and the clipboard holds "1.000 in".
+
+Test: `viewport_measure_test` `inchesAndCopy`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -9,3 +9,5 @@
 **Given** the top and bottom faces of a 10 mm high box measured, with the panel open.
-**When** the height is changed to 12 mm, then an edge made by a fillet is measured and the fillet is deleted.
+**When** the height is changed to 12 mm, then the rim of an 8 mm hole cut through the box is measured and the cut is deleted (HackCAD has no fillet yet).
 **Then** the value becomes 12 mm; after the deletion the pick is cleared and the panel says "The picked edge is gone".
+
+Test: `viewport_measure_test` `itFollowsTheModel`.
--- a/TC-4.md
+++ b/TC-4.md
@@ -9,3 +9,5 @@
 **Given** a saved project with a sketch open and a line half drawn.
-**When** Measure is started, three sizes are read and Esc is pressed twice.
+**When** Measure is started from the toolbar, three sizes are read and Esc is pressed twice.
 **Then** the project shows no unsaved change, the history has the same steps, the saved file is byte-identical after saving again, and the line can be finished from its first point.
+
+Test: `viewport_measure_test` `anOpenSketchStaysAsItWas`.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Measure starts from the toolbar, the View menu, command search or Shift+M, and also works while a sketch is open. The first click shows that thing's own size. The second shows the distance or angle between the two, with a grey line or arc and a label in the viewport. The next click starts over, so several sizes can be checked in a row. Esc clears, and a second Esc or "Done" closes the tool.
+**Requirement.** Measure starts from the toolbar, the View menu, command search or Shift+M, and also works while a sketch is open; there it starts from the toolbar, menu or search, as Shift+M is Midpoint inside a sketch (#144). The first click shows that thing's own size. The second shows the distance or angle between the two, with a grey line or arc and a label in the viewport. The next click starts over, so several sizes can be checked in a row. Esc clears, and a second Esc or "Done" closes the tool.
 
```
