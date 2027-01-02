---
id: DLG-CAM-07.CR-3
target: DLG-CAM-07
kind: revision
version: pending
date: 2027-01-02
issue: "#442"
summary: "as built (#442): Size of the holes stands below the file of the holes when they are drawn as rings with a wide line, with Inside the line, Middle of the line and Outside the line; what was chosen is kept with the board"
pins: [definition@0.12.4]
from: ee0b4439c937
to: 94ec79db2d72
---

## Clauses

@ E1 edit
~ Files of the board | files | A row each for "Top copper", "Bottom copper", "Holes" and "Board outline" with "Choose a file…" or the file's name and a cross that leaves the layer out; "The bottom is drawn as seen from below" once a bottom is chosen; {+"Size of the holes" below the holes when they are drawn as rings with a line that changes their size, with "Inside the line", "Middle of the line" and "Outside the line"; +}"Unit of the files" when a file does not name one; "Thickness" (1.6 mm), "Copper" (0.035 mm) and "Machine"
@ E3 edit
~ Findings | files | What is wrong, by layer and place, such as an outline that is not [-closed;-]{+closed, or holes drawn as wide rings, whose size has to be chosen;+} what is only worth knowing stands below it

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -21,2 +21,3 @@
       FormRow("Holes:") { HStack(spacing: 4) { PushButton("holes.dxf"); Text("×") } }
+      FormRow("Size of the holes:") { ComboBox("Inside the line") }
       FormRow("Board outline:") { HStack(spacing: 4) { PushButton("outline.svg"); Text("×") } }
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
-The files stay as they are: the project keeps what was read. A changed file is imported again as a new board.
+A file can draw a hole as a ring with a wide line. Then nobody but the member knows which edge of the line is the hole, so a list stands below the file with the question, and the findings name the first ring with its three sizes. The list is not there when the lines are thin.
+
+The files stay as they are: the project keeps what was read. A changed file is imported again as a new board. What was chosen about the lines of a layer is kept with the board, and a file of the same name is read the same way; the list shows it and can be changed.
```
