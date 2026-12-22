---
id: R-FEAT-030.CR-2
target: R-FEAT-030
kind: correction
version: 0.20.18
date: 2026-12-22
issue: "#320"
summary: "as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions"
from: 618085fdc2fe
to: 119220e66482
---

## Clauses

@ meta.source
- [F-FEAT-12.AC3, F-FEAT-12.C1, F-FEAT-12.C6]
+ [F-FEAT-12.AC3, F-FEAT-12.C1, F-FEAT-12.C6, F-FEAT-12.AC7]
@ meta.design
- [SCR-MODEL-15.E1, SCR-MODEL-15.E5, SCR-MODEL-15.E6, SCR-MODEL-15.I1, SCR-MODEL-15.I2]
+ [SCR-MODEL-15.I3, SCR-MODEL-15.E1, SCR-MODEL-15.E5, SCR-MODEL-15.E6, SCR-MODEL-15.I1, SCR-MODEL-15.I2]
@ C6 insert after C5
+ A-UI-1 MUST add each snap fit, living hinge or spring made with Model > Print features as one undoable step.
@ C7 insert after C6
+ A-UI-1 MUST fill in the clearance from the printer profile (slip for a snap fit, hinge for a spring) and name that profile under it; a clearance the member types replaces it and the step then keeps that value instead of following the printer.

## Files

```diff
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,15 @@
+---
+id: TC-3
+title: Undo and the printer's clearance
+verifies: [C6, C7]
+---
+
+Qt Test (`tests/shell/viewport_print_features_test.cpp`) and the random walk (`tests/core/document_walk_test.cpp`, module flex).
+
+**Given** a box and lid, and a printer with a slip fit of 0.2 mm.
+
+**When** Print features is opened for a snap fit and its Add is pressed.
+
+**Then** the clearance reads 0.2 mm with the line "0.2 mm: slip fit for this printer" (`aSnapFitJoinsLidAndBox`); the walk adds, edits and undoes snap fits, living hinges and springs and finds each change one undoable step. A spring's clearance is the hinge gap, 0.4 mm, with its line (`aCompressedSpringMovesTheLeverByItsTravel`).
+
+Not tested directly in the shell: that one Undo of the panel removes the whole step; the walk covers it in the core.
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 **As built (#136).** The step is `snap_fit` (`add_snap_fit`, `edit_snap_fit`); hook width, thickness, overlap, clearance and strain are step values with the defaults above, the nozzle and slip fit come from the printer. Hooks are spread evenly along the shared edge; dragging them in the viewport is not built yet.
+
+**In the panel.** Model > Print features adds each of the three as one Undo and fills the clearance from the printer profile with its source named (C6, C7); dragging hooks along the edge (SCR-MODEL-15 I2) is not built.
```
