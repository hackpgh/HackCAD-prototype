---
id: DLG-CAM-07.CR-4
target: DLG-CAM-07
kind: revision
version: pending
date: 2027-01-02
issue: "#443"
summary: "as built (#443): Lines of the top and Lines of the bottom stand below the copper when its file has nothing but closed lines, with Traces and Edges of copper"
pins: [definition@0.12.4]
from: 94ec79db2d72
to: 60a8942e7390
---

## Clauses

@ E1 edit
~ Files of the board | files | A row each for "Top copper", "Bottom copper", "Holes" and "Board outline" with "Choose a file…" or the file's name and a cross that leaves the layer out; "The bottom is drawn as seen from below" once a bottom is chosen;{+ "Lines of the top" and "Lines of the bottom" below the copper when its file has nothing but closed lines, with "Traces" and "Edges of copper";+} "Size of the holes" below the holes when they are drawn as rings with a line that changes their size, with "Inside the line", "Middle of the line" and "Outside the line"; "Unit of the files" when a file does not name one; "Thickness" (1.6 mm), "Copper" (0.035 mm) and "Machine"
@ E3 edit
~ Findings | files | What is wrong, by layer and place, such as an outline that is not closed, or holes drawn as wide rings, whose size has to be [-chosen;-]{+chosen, or copper of closed thin lines, which can be traces or edges;+} what is only worth knowing stands below it

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -19,2 +19,3 @@
       FormRow("Top copper:") { HStack(spacing: 4) { PushButton("top.svg"); Text("×") } }
+      FormRow("Lines of the top:") { ComboBox("Traces") }
       FormRow("Bottom copper:") { PushButton("Choose a file…") }
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,4 @@
 
+Copper of nothing but closed lines has the same kind of question: the lines are traces, or the edges of copper that the file does not fill. The list below that file asks it. When the lines are wider than a pen, they are traces, and the findings say so. The list is there for a change.
+
 The files stay as they are: the project keeps what was read. A changed file is imported again as a new board. What was chosen about the lines of a layer is kept with the board, and a file of the same name is read the same way; the list shows it and can be changed.
```
