---
id: R-APP-008.CR-1
target: R-APP-008
kind: revision
version: 0.4.2
date: 2026-12-14
issue: 5
summary: "as built (#5): several projects one after the other, Discard for one that was never saved, and what happens without the file"
from: 7d63b8a811d7
to: 11701f620792
---

## Clauses

@ C4 edit
~ A-UI-1 MUST offer recovery at the first start after a crash, with "Restore", "Open last saved version" and "Decide later", before any project can be [-opened.-]{+opened; several projects one after the other, the last one changed first, until one is open or "Decide later" is chosen.+}
@ C7 insert after C6
+ A-DOC-1 MUST keep the recovery data and say why when neither the saved file it belongs to nor a recovery copy is there.
@ C8 insert after C7
+ A-UI-1 MUST offer "Discard" in the place of "Open last saved version" for a project that was never saved, and ask before it deletes the data.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -9,3 +9,3 @@
 **Given** a child process that executes random commands, undos and redos and prints each ID once it is reported as done, with autosave set to 2 s.
-**When** the child is killed without warning after 1 to 10 s and its document is recovered.
+**When** the child is killed without warning after 1 to 10 s, all 50 running at the same time, and its document is recovered.
 **Then** in every run the recovered document equals a reference built from the printed IDs, or from those plus one more, and 10 undos give the expected earlier states.
--- a/TC-3.md
+++ b/TC-3.md
@@ -10,2 +10,2 @@
 **When** the app starts and "Decide later" is clicked; it restarts and "Restore" is clicked; then, with fresh data, "Open last saved version" is clicked.
-**Then** the dialog names "bracket" and "7 changes" each time and the start screen's buttons are disabled behind it; after "Decide later" the data still exists; after "Restore" the project shows "Unsaved changes"; after the last, the document equals the saved file and the data is gone.
+**Then** the dialog names "bracket" and "7 changes" each time and the window behind it is blocked; after "Decide later" the data still exists; after "Restore" the project shows "Unsaved changes"; after the last, the document equals the saved file and the data is gone.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: When the file or a part of the data is missing
+verifies: [C2, C3, C7]
+---
+
+GoogleTest, core, and Qt Test, shell.
+
+**Given** projects left behind by a crash, with a recovery copy and a change after it: one whose file is gone, one with a damaged journal line before the copy, and one whose journal ends before the copy; and one whose file was changed before there was a copy.
+**When** each is restored.
+**Then** the first two give the document at the crash, and the third the document of the copy; the last gives an error, in the dialog too, and its recovery data stays.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,11 @@
+---
+id: TC-6
+title: Projects without a file, and several at once
+verifies: [C4, C8]
+---
+
+Qt Test, shell.
+
+**Given** recovery data of a project that was never saved; then data of `bracket` and, one minute younger, of `shelf`.
+**When** the app starts and "Discard" is clicked, answered first with "Cancel" and the next time with "Discard"; then it starts with the two projects and "Restore" is clicked.
+**Then** the data is still there after "Cancel" and gone after "Discard"; the dialog asks about `shelf` first, and `bracket` is left for the next start.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,6 @@
 **Requirement.** Every finished change, undo and redo is added to a journal before the app reports it as done. After a crash the project is rebuilt from the last recovery copy (or the saved file) plus the journal, including the undo list. A half-written last entry is ignored. If an entry cannot be replayed, recovery stops just before it and says how many changes were left out. At the first start after a crash, the app asks before anything else: "Restore", "Open last saved version" or "Decide later". Choosing the saved version opens it exactly as saved and deletes the recovery data; deciding later keeps it. A project that is simply open in another HackCAD window is not treated as crashed.
+
+The journal is replayed from the saved file, or from the new project, because that brings back every undo step since. When the file is missing or is not the same any more, or the journal is damaged, the newest recovery copy is the start; the undo list then begins at that copy. In the first minute after a change there is no copy yet, so if the file disappears in that time too, there is nothing to rebuild from.
+
+"Handed to the operating system" protects against a crash of HackCAD, not against a power cut: after one, the last changes may be missing, but those up to the last recovery copy are on the disk.
 
```
