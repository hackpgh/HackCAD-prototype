---
id: R-APP-029
title: A Name field in Properties
status: active
version: 0.18.0
rev: 0
page: REQ.APP
slot: reqs
order: 29
source: [F-APP-6.C2, F-APP-6.AC3, SRC-41]
constrained_by: [A-UI-1]
requires: [R-APP-028]
design: [SCR-MODEL-01.E6, SCR-SKETCH-02.E7, SCR-SKETCH-02.I3]
hash: 4b188cb9b92f
---

C1: A-UI-1 MUST show a field labelled "Name" at the top of the Properties panel with the name of the one part, sketch or step selected in the Model workspace, and none when several or none are selected.
C2: A-UI-1 MUST show the Name field of the open sketch at the top of the right panel while a sketch is open, above the Constraints list and any shape section.
C3: A-UI-1 MUST rename as R-APP-028 does, with its rules and reasons, when Enter is pressed in the Name field or the field is left with a changed name, and put the old name back on Esc or when the name is refused and the field is left.
C4: A-UI-1 MUST show in the Name field a name changed elsewhere, or by undo or redo, at once.
C5: A-UI-1 MUST give the field the accessible name "Name" and its reason the role of an alert.
V1: A name typed into Properties that does not show in the model tree, or a refused name that is kept.
<!-- file: TC-1.md -->
---
id: TC-1
title: Rename from Properties
verifies: [C1, C2, C3, C4, C5]
---

Qt Test, shell.

**Given** the project of R-APP-028 TC-1.

**When** Sketch 1 is selected in the model tree and "Holes" typed into the Name field followed by Enter; Part 1 is selected and "Lid" typed and the field left by a click in the view; Sketch 1 and Part 1 are both selected; Sketch 1 is opened, "Holes 2" typed into its Name field and Esc pressed; then "" typed and the field left; then undo is pressed after the sketch is finished.

**Then** the field reads "Sketch 1" and then shows "Holes" in the tree; Part 1 becomes "Lid"; with two selected no Name field shows; in the open sketch the field stands above "Constraints" and Esc keeps "Holes"; the empty name shows "A name can't be empty" and "Holes" stays; after undo the field of the selected part reads "Part 1"; the field is named "Name" for screen readers.
<!-- file: prose.md -->
**Requirement.** The Properties panel shows a Name field for the one selected part, sketch or step, and the open sketch's panel has it above its constraints. Editing it renames with the rules of R-APP-028.

**Rationale.** Testers looked for the name in the sketch's properties beside its rules (SRC-41). Leaving the field keeps a valid name, as other fields of the panel do, so a name is not lost by clicking into the view.

**Verification.** Qt Test on the panel with the model tree beside it.
