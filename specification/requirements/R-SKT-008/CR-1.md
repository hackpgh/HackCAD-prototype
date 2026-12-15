---
id: R-SKT-008.CR-1
target: R-SKT-008
kind: revision
version: 0.8.12
date: 2026-12-15
issue: "#15"
summary: "as built (#15): what moving the view, keys, undo, drags and closing do in the middle of a shape; the origin and existing points as snaps; regions found by the sketch solver"
from: 76358db2472f
to: 83a34bfb705e
---

## Clauses

@ meta.design
- [SCR-SKETCH-01.E1, SCR-SKETCH-01.E4, SCR-SKETCH-01.I3, SCR-SKETCH-01.I4, SCR-SKETCH-01.I7]
+ [SCR-SKETCH-01.E1, SCR-SKETCH-01.E4, SCR-SKETCH-01.E12, SCR-SKETCH-01.I3, SCR-SKETCH-01.I4, SCR-SKETCH-01.I7, SCR-SKETCH-01.I10, SCR-SKETCH-01.I11, SCR-SKETCH-01.I12]
@ C2 edit
~ A-UI-1 MUST draw an arc tangent to the line when the member drags from [-a line's-]{+the+} end point{+ of a line or arc+} with the Line tool.
@ C11 edit
~ A-DOC-1 MUST record each finished shape as one undo [-step.-]{+step, and each line of a chain as one.+}
@ C12 insert after C11
+ A-UI-1 MUST end a chain of lines also on Enter and when it comes back to its first point.
@ C13 insert after C12
+ A-UI-1 MUST keep an unfinished shape while the view is panned, orbited, zoomed or scrolled, and place its points where the pointer is on the sketch's plane.
@ C14 insert after C13
+ A-UI-1 MUST drop only the unfinished shape when another tool is chosen, and keep everything that is finished.
@ C15 insert after C14
+ A-UI-1 MUST continue a chain from the last line that is left when lines of it are undone while it is drawn.
@ C16 insert after C15
+ A-UI-1 MUST place the next point of a shape also where a drag from the one before ends.
@ C17 insert after C16
+ A-UI-1 MUST refuse to place a point while the sketch is seen from its side, and say so in the hint bar.

## Files

```diff
--- /dev/null
+++ b/TC-10.md
@@ -0,0 +1,13 @@
+---
+id: TC-10
+title: Closing a chain
+verifies: [C12]
+---
+
+Framework: Qt Test, `viewport_drawing_test`.
+
+**Given** a chain of three sides of a rectangle.
+
+**When** its first point is clicked.
+
+**Then** the outline is closed and no line is being drawn any more.
--- /dev/null
+++ b/TC-11.md
@@ -0,0 +1,13 @@
+---
+id: TC-11
+title: A slot whose centres are placed with a drag
+verifies: [C16]
+---
+
+Framework: Qt Test, `viewport_drawing_test`.
+
+**Given** the Slot tool.
+
+**When** the pointer is dragged from (-40, 30) to (-20, 30), and (-20, 35) is clicked.
+
+**Then** the sketch has one slot with its two arcs and its construction centre line.
--- /dev/null
+++ b/TC-12.md
@@ -0,0 +1,13 @@
+---
+id: TC-12
+title: A sketch seen from its side
+verifies: [C17]
+---
+
+Framework: Qt Test, `viewport_drawing_test`.
+
+**Given** the Line tool, and a view along the plane of the sketch.
+
+**When** the view is clicked.
+
+**Then** no line is started and the hint bar reads "The sketch is seen from the side. Turn the view to draw in it".
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: Moving the view in the middle of a shape
+verifies: [C13]
+---
+
+Framework: Qt Test, `viewport_drawing_test`.
+
+**Given** the Circle tool with its centre placed at (5, 10).
+
+**When** the view is zoomed with the wheel, orbited with the middle button, panned in Pan mode, orbited in Orbit mode and tilted by 20° in perspective, and then the place (5, 22) is clicked.
+
+**Then** one circle exists, around (5, 10) with a radius of 12 mm.
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: Keys and other tools in the middle of a shape
+verifies: [C12, C14]
+---
+
+Framework: Qt Test, `viewport_drawing_test`.
+
+**Given** a chain with one finished line.
+
+**When** Enter is pressed; then a new line is started and the Rectangle tool is chosen.
+
+**Then** Enter ends the chain and keeps the line, the started line is dropped, the Rectangle tool is on, and the sketch has one line.
--- /dev/null
+++ b/TC-9.md
@@ -0,0 +1,13 @@
+---
+id: TC-9
+title: Undo in the middle of a chain
+verifies: [C11, C15]
+---
+
+Framework: Qt Test, `viewport_drawing_test`.
+
+**Given** a chain of three lines that is still being drawn.
+
+**When** Undo is chosen once and the next point is clicked.
+
+**Then** the sketch has three lines, the last one starts at the end of the second, and three more undos empty the sketch.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Lines are drawn from click to click and joined at their ends; a double-click or Esc stops. Dragging from the end of a line gives an arc that continues it smoothly. An arc can be drawn from three points or from centre, start and end; a circle from its centre and a point on it. A rectangle is drawn from two corners, or from the centre while Ctrl is held. It is four joined lines that stay level and upright, and a centred one stays centred.
+**Requirement.** Lines are drawn from click to click and joined at their ends; a double-click, Esc or Enter stops, and so does a click on the first point, which closes the outline. Dragging from the end of a line gives an arc that continues it smoothly. An arc can be drawn from three points or from centre, start and end; a circle from its centre and a point on it. A rectangle is drawn from two corners, or from the centre while Ctrl is held or "From the centre" is ticked. It is four joined lines that stay level and upright, and a centred one stays centred.
 
@@ -4,3 +4,5 @@
 
-Any item can be turned into a dashed construction helper, which guides other geometry but makes no region. Each finished shape is one undo step.
+Any item can be turned into a dashed construction helper, which guides other geometry but makes no region. Each finished shape is one undo step; in a chain, each line is one.
+
+The view can be moved, turned and zoomed in the middle of a shape, also with Pan and Orbit, and the shape is still there. Choosing another tool drops only what is not finished. After an undo in the middle of a chain the next line starts at the end that is left. When the sketch is seen from its side, a click would land far away, so nothing is placed and the hint bar says to turn the view.
 
@@ -16 +18,7 @@
 - TC-6 (GoogleTest): Undo takes back a whole shape.
+- TC-7 (Qt Test): Moving the view in the middle of a shape.
+- TC-8 (Qt Test): Keys and other tools in the middle of a shape.
+- TC-9 (Qt Test): Undo in the middle of a chain.
+- TC-10 (Qt Test): Closing a chain.
+- TC-11 (Qt Test): A slot whose centres are placed with a drag.
+- TC-12 (Qt Test): A sketch seen from its side.
```
