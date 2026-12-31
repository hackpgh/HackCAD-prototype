---
id: R-CAM-023.CR-3
target: R-CAM-023
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96), after a review: files left from earlier posts are named, arcs say from where their centre counts, names of files differ for certain, a scale is a factor, commands that may hide a spindle start are refused, and any change of the profile that changes a file makes a dry run due again"
from: 4d324dc55d8b
to: 92c230803f12
---

## Clauses

@ meta.design
- [DLG-CAM-03.E5, DLG-CAM-03.S1, DLG-CAM-03.S2, DLG-CAM-03.S6, DLG-CAM-03.I1, UXR-CAM-001.C2, UXR-CAM-001.C3]
+ [DLG-CAM-03.E5, DLG-CAM-03.S1, DLG-CAM-03.S2, DLG-CAM-03.S6, DLG-CAM-03.S7, DLG-CAM-03.I1, UXR-CAM-001.C2, UXR-CAM-001.C3]
@ C16 insert after C15
+ A-UI-1 MUST name, before and after saving, the files of earlier posts of the job that are still there and that this post does not replace, with a warning not to run those that no longer match, and MUST NOT delete them.

## Files

```diff
--- /dev/null
+++ b/TC-9.md
@@ -0,0 +1,13 @@
+---
+id: TC-9
+title: Files left from an earlier post
+verifies: [C16]
+---
+
+**Runner.** Qt Test (shell)
+
+**Given** a job of two bits that was posted with one file for each bit.
+
+**When** the second operation is deleted, and the job is posted again with Replace.
+
+**Then** the dialog names the second file before and after saving, with "Do not run them", and the file is still there.
--- a/prose.md
+++ b/prose.md
@@ -12,2 +12,3 @@
 - The G-code post must remember the fingerprint of the posted job, and the app window must say that the files no longer match when the job changes.
+- The app window must name, before and after saving, the files of earlier posts of the job that are still there and that this post does not replace. It must warn not to run those that no longer match, and must not delete them.
 
@@ -15,3 +16,3 @@
 
-**As built.** A post always makes the files of the whole job. A number above the machine's limit does not reach the post: the path is planned with the lower limit, and the lower limit makes the simulation old. Besides the checks above, a job is refused for a setup in which nothing is cut, for a blank whose thickness at a cut is not certain, for a thread that the machine cannot cut, for a template that cannot be used and for a machine that is no longer there. What was posted is remembered on this computer for a project that has a file, and otherwise while the project is open.
+**As built.** A post always makes the files of the whole job. A number above the machine's limit does not reach the post: the path is planned with the lower limit, and the lower limit makes the simulation old. Besides the checks above, a job is refused for a setup in which nothing is cut, for a blank whose thickness at a cut is not certain, for a thread that the machine cannot cut, for a template that cannot be used and for a machine that is no longer there. What was posted is remembered on this computer for a project that has a file, and otherwise while the project is open. That goes for every file of the earlier posts too: when a job that had three files gets two, the third is named until somebody deletes it. A file that was moved, renamed or posted on another computer is not known.
 
```
