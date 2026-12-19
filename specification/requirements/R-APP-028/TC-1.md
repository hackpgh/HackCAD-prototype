---
id: TC-1
title: Rename a sketch and a part by double-click
verifies: [C1, C2, C4, C7, C8]
---

Qt Test, shell.

**Given** a project with Part 1 holding Sketch 1 on the Top plane and Extrude 1 built from it, Sketch 1 not open.

**When** the name of Sketch 1 in the model tree is double-clicked, "Hinge holes" is typed and Enter pressed; then Part 1's name is double-clicked, "Lid" typed and Enter pressed; then undo is pressed once; then the name of Extrude 1 is double-clicked, "Plate" typed and Esc pressed.

**Then** after the first double-click a field with "Sketch 1" selected stands over the row, no sketch is open and the history is not rolled back; after Enter the tree, the Sketches tab, the history bar step and the label "Hinge holes · on Top plane" show the new name; Part 1 is shown as "Lid"; the undo brings back "Part 1" everywhere and keeps "Hinge holes"; after Esc the step is still "Extrude 1".
