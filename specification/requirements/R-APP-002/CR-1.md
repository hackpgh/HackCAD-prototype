---
id: R-APP-002.CR-1
target: R-APP-002
kind: revision
version: 0.3.4
date: 2026-12-14
issue: 3
summary: "as built (#3): groups by field, names of steps in the Edit menu; workspaces and autosave not there to test yet"
from: 0ce2afd68e6b
to: c9eafb701239
---

## Clauses

@ C4 edit
~ A-DOC-1 MUST treat commands [-sent-]{+that+} [-as-]{+follow+} [-one-]{+each+} [-group,-]{+other with the same `group`,+} such as one drag, as a single undo [-step.-]{+step; another command, an undo or a redo ends the group.+}
@ C7 insert after C6
+ A-UI-1 MUST name a step that adds a feature by the feature's name alone, and any other step by "Create", "Edit", "Rename" or "Delete" and the name of what it worked on.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -9,3 +9,3 @@
 **Given** a document with commands A and B, then a group of 30 distance changes sent as one drag.
-**When** undo runs once; then an autosave and a save run; then undo runs once more; then command C is committed.
+**When** undo runs once; then the document is written to a file twice, as an autosave and a save would, and redo and undo run once each; then undo runs once more; then command C is committed.
 **Then** the first undo reverts all 30 changes, the second reverts B, and after C redo returns "nothing to redo".
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,4 +8,6 @@
 
-**Given** a project where "Extrude 1" and then "Fillet 2" were made.
-**When** the Drawing tab is opened and Ctrl+Z (Cmd+Z on macOS) is pressed twice.
-**Then** the Edit menu reads "Undo Fillet 2" before the first press and "Undo Extrude 1" after it; after the second, Undo is disabled and Redo reads "Redo Extrude 1".
+**Given** the window of a project where part "Box", "Extrude 1" and then "Extrude 2" were made.
+**When** Ctrl+Z (Cmd+Z on macOS) is pressed three times, and then Shift+Ctrl+Z three times.
+**Then** the Edit menu reads "Undo Extrude 2" before the first press and "Undo Extrude 1" after it; after the third, Undo is disabled and Redo reads "Redo Create Box"; at the end Undo reads "Undo Extrude 2" and Redo is disabled.
+
+Not covered yet: the same in another workspace, because there are no workspace tabs.
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: The menu says what kind of step
+verifies: [C7]
+---
+
+Qt Test, shell.
+
+**Given** an empty project.
+**When** a part "Top & bottom" is created, an extrude is added and edited, and the part is renamed to "Base" and deleted.
+**Then** the Edit menu offers to undo "Create Top & bottom", "Extrude 1", "Edit Extrude 1", "Rename Base" and "Delete Base" in turn.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,6 @@
-**Requirement.** Every committed change since the project was opened can be undone, in reverse order, without a limit, and redone. Undo restores the earlier document exactly; redo restores the later one. A new change after an undo clears the redo list. Changes that belong together, such as one drag, undo as one step. Saving, autosaving and changing workspace do not affect the lists. Ctrl/Cmd+Z undoes and Shift+Ctrl/Cmd+Z redoes everywhere, and the Edit menu names the step, as in "Undo Fillet 2".
+**Requirement.** Every committed change since the project was opened can be undone, in reverse order, without a limit, and redone. Undo restores the earlier document exactly; redo restores the later one. A new change after an undo clears the redo list. Changes that belong together, such as one drag, undo as one step. Saving, autosaving and changing workspace do not affect the lists. Ctrl/Cmd+Z undoes and Shift+Ctrl/Cmd+Z redoes everywhere, and the Edit menu names the step, as in "Undo Fillet 2", "Undo Edit Extrude 1" or "Undo Delete Base".
 
 The undo list is not stored in the project file, so it starts empty when a saved project is opened (assumed; the sources do not say). After a crash it comes back, because the log is replayed (R-APP-008).
+
+There are no workspaces yet, so the shortcuts are proven in the one window there is. The tabs come with R-TYPE-005, and C6 needs its test there as well. Autosave comes with R-APP-007.
 
```
