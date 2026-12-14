**Requirement.** Every committed change since the project was opened can be undone, in reverse order, without a limit, and redone. Undo restores the earlier document exactly; redo restores the later one. A new change after an undo clears the redo list. Changes that belong together, such as one drag, undo as one step. Saving, autosaving and changing workspace do not affect the lists. Ctrl/Cmd+Z undoes and Shift+Ctrl/Cmd+Z redoes everywhere, and the Edit menu names the step, as in "Undo Fillet 2", "Undo Edit Extrude 1" or "Undo Delete Base".

The undo list is not stored in the project file, so it starts empty when a saved project is opened (assumed; the sources do not say). After a crash it comes back, because the log is replayed (R-APP-008).

There are no workspaces yet, so the shortcuts are proven in the one window there is. The tabs come with R-TYPE-005, and C6 needs its test there as well. Autosave comes with R-APP-007.

**Rationale.** Members experiment only when going back is certain (AP-1, SRC-16#p1).

**Verification.** GoogleTest runs 500 random changes back and forth. Qt Test checks the shortcuts and menu.
