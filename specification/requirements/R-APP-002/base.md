---
id: R-APP-002
title: Undo and redo without a limit
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 2
source: [F-APP-2.AC1, F-APP-2.C1, F-APP-2.C2]
constrained_by: [A-DOC-1, A-UI-1]
design: [SCR-SHELL-02.I6, SCR-SHELL-02.I3, FL-SHELL-01]
requires: [R-APP-001]
hash: 0ce2afd68e6b
---

C1: A-DOC-1 MUST be able to undo every committed command since the document was opened, in reverse order, with no fixed limit.
C2: A-DOC-1 MUST restore exactly the earlier document on undo and exactly the later one on redo.
C3: A-DOC-1 MUST clear the redo list when a new command is committed after an undo.
C4: A-DOC-1 MUST treat commands sent as one group, such as one drag, as a single undo step.
C5: A-DOC-1 MUST keep the undo and redo lists unchanged by an autosave, a save or a change of workspace.
C6: A-UI-1 MUST bind undo to Ctrl/Cmd+Z and redo to Shift+Ctrl/Cmd+Z in every workspace, name the step in the Edit menu ("Undo Fillet 2"), and disable each command when there is nothing to undo or redo.
V1: After any number of undos the document text equals the text recorded at that point.
<!-- file: TC-1.md -->
---
id: TC-1
title: 500 mixed changes there and back
verifies: [C1, C2]
---

GoogleTest, core; random seed fixed at 1.

**Given** an empty document, and 500 random commands (create, edit, rename and delete parts and features), recording the serialised text after each.
**When** undo runs 500 times, then redo 500 times.
**Then** the text after each undo and redo equals the recorded text for that position; the 501st undo returns "nothing to undo" and changes nothing.
<!-- file: TC-2.md -->
---
id: TC-2
title: Redo list, groups and saving
verifies: [C3, C4, C5]
---

GoogleTest, core.

**Given** a document with commands A and B, then a group of 30 distance changes sent as one drag.
**When** undo runs once; then an autosave and a save run; then undo runs once more; then command C is committed.
**Then** the first undo reverts all 30 changes, the second reverts B, and after C redo returns "nothing to redo".
<!-- file: TC-3.md -->
---
id: TC-3
title: Shortcuts and menu text
verifies: [C6]
---

Qt Test, shell.

**Given** a project where "Extrude 1" and then "Fillet 2" were made.
**When** the Drawing tab is opened and Ctrl+Z (Cmd+Z on macOS) is pressed twice.
**Then** the Edit menu reads "Undo Fillet 2" before the first press and "Undo Extrude 1" after it; after the second, Undo is disabled and Redo reads "Redo Extrude 1".
<!-- file: prose.md -->
**Requirement.** Every committed change since the project was opened can be undone, in reverse order, without a limit, and redone. Undo restores the earlier document exactly; redo restores the later one. A new change after an undo clears the redo list. Changes that belong together, such as one drag, undo as one step. Saving, autosaving and changing workspace do not affect the lists. Ctrl/Cmd+Z undoes and Shift+Ctrl/Cmd+Z redoes everywhere, and the Edit menu names the step, as in "Undo Fillet 2".

The undo list is not stored in the project file, so it starts empty when a saved project is opened (assumed; the sources do not say). After a crash it comes back, because the log is replayed (R-APP-008).

**Rationale.** Members experiment only when going back is certain (AP-1, SRC-16#p1).

**Verification.** GoogleTest runs 500 random changes back and forth. Qt Test checks the shortcuts and menu.
