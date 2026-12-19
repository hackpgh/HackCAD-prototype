---
id: R-APP-028
title: Rename a part, a sketch or a step in place
status: active
version: 0.18.0
rev: 0
page: REQ.APP
slot: reqs
order: 28
source: [F-APP-6.C1, F-APP-6.C3, F-APP-6.C4, F-APP-6.AC1, F-APP-6.AC2, F-APP-6.AC4, F-APP-6.AC5, F-APP-6.AC6, SRC-41]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-APP-002, R-SKT-038]
design: [SCR-MODEL-01.E1, SCR-MODEL-01.E2, SCR-MODEL-01.S6, SCR-MODEL-01.I4, SCR-MODEL-01.I6, SCR-SKETCH-06.I2, SCR-SKETCH-06.I4, SCR-SKETCH-01.I1, UC-MODEL-13]
hash: c9e69e68d8a8
---

C1: A-UI-1 MUST put a name field over a row's name, with the whole name selected, on a double-click on the name of a part, step or sketch row in the model tree or on a row of the Sketches tab, on F2 with one such row selected, and on Rename in the row's right-click menu.
C2: A-UI-1 MUST NOT open a sketch, roll back the history or change the selection on that double-click, beyond selecting the row that was double-clicked.
C3: A-UI-1 MUST open or close a part with a single click on its arrow, and start no rename from a click on the arrow.
C4: A-UI-1 MUST keep the new name on Enter, and keep the old name on Esc, on a click elsewhere and when the focus leaves the field.
C5: A-DOC-1 MUST refuse a name that is empty or only spaces with "A name can't be empty", and refuse a name that another part of the project has, for a part, or that another sketch or step of the project has, for a sketch or step, with "Another part is called ‹name›", "Another sketch is called ‹name›" or "Another step is called ‹name›", comparing after taking spaces off both ends and ignoring letter case, and leave the project unchanged.
C6: A-UI-1 MUST show the reason of C5 under the field while the field stays open, and keep the field open on Enter until the name is accepted or Esc is pressed.
C7: A-DOC-1 MUST rename with the commands rename_part and rename_feature as one undo step, keep the name without the spaces at its ends, and change nothing when the name is the same.
C8: A-UI-1 MUST show a new name, after a rename and after its undo or redo, in the model tree, the Sketches tab, the history bar, the label of a sketch drawn in place, tooltips and the Name field of R-APP-029 without a reload of the project.
C9: A-UI-1 MUST open a sketch for editing on Enter on its row in the model tree or the Sketches tab, and on Edit sketch in the row's right-click menu.
C10: A-UI-1 MUST offer a right-click menu on the rows of the model tree and the Sketches tab with, for a sketch, Edit sketch, Rename and Delete; for a part, Rename and Delete; and for a step, Edit, Rename and Delete, each doing what the same entry in the history bar's menu does.
C11: A-UI-1 MUST give the name field the accessible name "New name of ‹name›" and make the reason of C6 heard when it appears.
V1: A double-click on a sketch's name opens the sketch, or a rename that one undo does not take back everywhere.
<!-- file: TC-1.md -->
---
id: TC-1
title: Rename a sketch and a part by double-click
verifies: [C1, C2, C4, C7, C8]
---

Qt Test, shell.

**Given** a project with Part 1 holding Sketch 1 on the Top plane and Extrude 1 built from it, Sketch 1 not open.

**When** the name of Sketch 1 in the model tree is double-clicked, "Hinge holes" is typed and Enter pressed; then Part 1's name is double-clicked, "Lid" typed and Enter pressed; then undo is pressed once; then the name of Extrude 1 is double-clicked, "Plate" typed and Esc pressed.

**Then** after the first double-click a field with "Sketch 1" selected stands over the row, no sketch is open and the history is not rolled back; after Enter the tree, the Sketches tab, the history bar step and the label "Hinge holes · on Top plane" show the new name; Part 1 is shown as "Lid"; the undo brings back "Part 1" everywhere and keeps "Hinge holes"; after Esc the step is still "Extrude 1".
<!-- file: TC-2.md -->
---
id: TC-2
title: Names that are refused
verifies: [C5, C6, C11]
---

Qt Test, shell.

**Given** the project of TC-1 with a second sketch, Sketch 2, and a second part, Part 2.

**When** Sketch 2 is renamed to "", to "   ", to "sketch 1 " and then to "Hinge"; Part 2 is renamed to "PART 1".

**Then** the first two show "A name can't be empty" under the open field and Enter keeps it open; the third shows "Another sketch is called Sketch 1"; the fourth is accepted; "PART 1" shows "Another part is called Part 1"; the field's accessible name is "New name of Sketch 2" and each reason is announced; the project changes only with "Hinge".
<!-- file: TC-3.md -->
---
id: TC-3
title: The arrow, Enter, F2 and the menu
verifies: [C3, C9, C10]
---

Qt Test, shell.

**Given** the project of TC-1 with Part 1 expanded.

**When** Part 1's arrow is clicked twice; Sketch 1's row is selected and Enter pressed, and the sketch finished; F2 is pressed on the selected row and Esc; the row's right-click menu is opened for Sketch 1, for Part 1 and for Extrude 1, and Edit sketch is chosen for Sketch 1; in the Sketches tab Enter is pressed on Sketch 1.

**Then** the arrow closes and opens Part 1 and no name field appears; Enter opens Sketch 1 for editing; F2 puts the name field over the row; the menus list Edit sketch, Rename, Delete; Rename, Delete; and Edit, Rename, Delete; Edit sketch and Enter in the Sketches tab open Sketch 1.
<!-- file: prose.md -->
**Requirement.** A double-click on a name in the model tree or the Sketches tab renames it in place, as F2 and Rename in the row's menu do; Enter keeps it, Esc keeps the old one. An empty or taken name is refused with its reason under the field. One undo takes a rename back, and the name changes everywhere at once. A sketch opens from the lists with Enter or Edit sketch; the history bar and the sketch drawn in the 3D view still open it on a double-click.

**Rationale.** Testers expected a double-click on the name to rename it, as in a file browser, and could not tell their sketches apart (SRC-41). The core already had rename_part and rename_feature; only the history bar used them. Names are compared without letter case, so "Lid" and "lid" do not stand side by side in a list; parts and steps have separate name spaces because a step's name is used inside its part's history and a part's name in parameters and exports.

**Verification.** Qt Test on the model tree and the Sketches tab with simulated double-clicks and keys, reading the names in each place.
