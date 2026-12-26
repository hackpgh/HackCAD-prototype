---
id: R-WOOD-002.CR-1
target: R-WOOD-002
kind: revision
version: pending
date: 2026-12-26
issue: "#73"
summary: "as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel"
from: 52d2cc059249
to: 29b901c08930
---

## Clauses

@ meta.design
- [SCR-WOOD-01.E2, SCR-WOOD-01.E3, SCR-WOOD-01.E4, SCR-WOOD-01.E5, SCR-WOOD-01.S1, SCR-WOOD-01.I1, SCR-WOOD-01.I2]
+ [SCR-WOOD-01.E2, SCR-WOOD-01.E3, SCR-WOOD-01.E4, SCR-WOOD-01.E5, SCR-WOOD-01.E6, SCR-WOOD-01.S1, SCR-WOOD-01.S4, SCR-WOOD-01.I1, SCR-WOOD-01.I2, SCR-WOOD-01.I4, SCR-WOOD-01.I5]
@ C8 insert after C7
+ A-DOC-1 MUST give a new part the stock chosen for the parts drawn next, or that of the project when there is none.
@ C9 insert after C8
+ A-DOC-1 MUST let the actual sizes of a stock be changed for this project alone, keeping those of the library to return to.
@ C10 insert after C9
+ A-UI-1 MUST let the sheet or board at the origin be taken away; one lies there at a time.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: New parts
+verifies: [C8]
+---
+
+GoogleTest.
+
+**Given** a project with birch plywood as project stock,
+**when** a part is made, 3/4 in MDF is chosen for the parts drawn next, and another part is made,
+**then** the first is birch plywood and the second MDF.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,11 @@
+---
+id: TC-6
+title: Sizes of this project
+verifies: [C9]
+---
+
+Qt Test.
+
+**Given** a project that uses 3/4 in plywood,
+**when** the thickness 0.7 in is saved for this project only, then 0, then Reset to library is clicked,
+**then** the panel says "edited · library says 23/32 in", 0 is refused naming the thickness and 0.7 in stays, and then it is 23/32 in again.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,11 @@
+---
+id: TC-7
+title: A board from the library to the view
+verifies: [C4, C7, C10]
+---
+
+Qt Test.
+
+**Given** an empty Woodworking project,
+**when** the card of walnut 4/4 is dropped on the view, milled to 3/4 and then to 2, and Take the board away is clicked,
+**then** the board lies in sight at the origin and is no part, the list reads 1 in and 3/4 in, 2 is refused with "A board can't be milled thicker than it is", and the board is gone.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** Using a stock adds it to the project's own list, with a copy of its sizes, so the project opens on any computer. One stock can be the project's stock. Its thickness is then available everywhere as `stock.thickness` (and `stock.width`, `stock.name`): the milled thickness if one was given, else the actual one. Inside a part, the names mean that part's stock. Rough boards take a milled thickness, such as 3/4 for walnut 4/4, or a square, such as `leg_sq` for maple 12/4; more than the rough thickness is refused. If a thickness changes, parts and joints follow. "Use this stock", or a double-click on the card, sets the stock of the selected parts or of the next ones drawn. In an empty model it also places a sheet to cut from; that sheet is not a part.
+
+The stock chosen for the parts drawn next stays until another is chosen; choosing the project's stock clears it, so the last choice always counts. The sizes can also be corrected for one project alone. A stock has one milled size in a project: the same board milled to two thicknesses needs a second entry in the library.
 
```
