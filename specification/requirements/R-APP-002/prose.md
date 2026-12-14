**Requirement.** Every committed change since the project was opened can be undone, in reverse order, without a limit, and redone. Undo restores the earlier document exactly; redo restores the later one. A new change after an undo clears the redo list. Changes that belong together, such as one drag, undo as one step. Saving, autosaving and changing workspace do not affect the lists. Ctrl/Cmd+Z undoes and Shift+Ctrl/Cmd+Z redoes everywhere, and the Edit menu names the step, as in "Undo Fillet 2".

The undo list is not stored in the project file, so it starts empty when a saved project is opened (assumed; the sources do not say). After a crash it comes back, because the log is replayed (R-APP-008).

**Rationale.** Members experiment only when going back is certain (AP-1, SRC-16#p1).

**Verification.** GoogleTest runs 500 random changes back and forth. Qt Test checks the shortcuts and menu.
