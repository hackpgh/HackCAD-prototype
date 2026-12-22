---
id: TC-3
title: Undo and the printer's clearance
verifies: [C6, C7]
---

Qt Test (`tests/shell/viewport_print_features_test.cpp`) and the random walk (`tests/core/document_walk_test.cpp`, module flex).

**Given** a box and lid, and a printer with a slip fit of 0.2 mm.

**When** Print features is opened for a snap fit and its Add is pressed.

**Then** the clearance reads 0.2 mm with the line "0.2 mm: slip fit for this printer" (`aSnapFitJoinsLidAndBox`); the walk adds, edits and undoes snap fits, living hinges and springs and finds each change one undoable step. A spring's clearance is the hinge gap, 0.4 mm, with its line (`aCompressedSpringMovesTheLeverByItsTravel`).

One Undo of the panel removes the whole step for a snap fit, a living hinge and a spring: `oneUndoTakesBackWholeStep` in the Qt Test, Redo brings it back; the walk covers it in the core as well.
