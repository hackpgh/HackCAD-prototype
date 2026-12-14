---
id: R-APP-011.CR-1
target: R-APP-011
kind: revision
version: 0.4.5
date: 2026-12-14
issue: "#8"
summary: "as built (#8): the question before another project takes the place of the open one, and what happens when saving fails"
from: f2dc3a3dc799
to: 9091d28de5ca
---

## Clauses

@ C7 insert after C6
+ A-UI-1 MUST ask the same question before another project is created or opened in the place of one with unsaved changes, and keep that project with its recovery data until the other one is open.
@ C8 insert after C7
+ A-UI-1 MUST say why saving failed, offer "Save as…", and not replace a file that the member was not asked about.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: Nothing is lost on the way
+verifies: [C7, C8]
+---
+
+Qt Test, shell, with a recovery folder.
+
+**Given** a project "cube" with unsaved changes, a good project file, a damaged one, and a project restored after a crash.
+**When** the good file is opened with "Cancel" and then with "Don't save"; the damaged one is opened with "Don't save"; "cube" is saved into a folder that does not exist and then elsewhere; it is saved as `block`, where `block.hackcad` is another file; and the restored project is closed with "Cancel", closed with "Don't save", and, restored once more, saved.
+**Then** "cube" and its recovery data stay after "Cancel" and after the damaged file, with a message naming the reason; the good file opens only after "Don't save"; the failed save names its reason and offers "Save as…"; the place is asked for again and the other file is unchanged; and the recovery data of the restored project lasts until "Don't save" or the save.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** The status bar always shows whether the project is saved and which units and precision it uses. It sums up the selection, such as "1 face · 1,600 mm²". It also has room for one message from the active workspace and shows how long the last rebuild took, for 5 seconds (assumed). Ctrl/Cmd+S saves; a new project asks for a place once and suggests its name. Closing with unsaved changes asks "Save changes to ‹name›?" with Save, Don't save and Cancel. Cancel, or a failed save, keeps the project open. A read-only or locked file offers "Save as…".
+
+The same question comes before another project is created or opened. If that project cannot be opened, the old one stays open with its changes, even after "Don't save". A failed save says why and offers another place. When the app adds the ending `.hackcad` to a typed name and a file of that name is there already, it asks for the place again instead of replacing that file.
 
```
