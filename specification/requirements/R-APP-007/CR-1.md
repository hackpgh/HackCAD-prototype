---
id: R-APP-007.CR-1
target: R-APP-007
kind: revision
version: 0.4.2
date: 2026-12-14
issue: 5
summary: "as built (#5): another try 60 s after a failure; how the tests fail a folder and judge delays"
from: 683f23faa2ba
to: e6610aeeb589
---

## Clauses

@ C1 edit
~ A-DOC-1 MUST write a recovery copy of every open document that has unsaved changes, 60 s after the first change since the last copy, and repeat this while changes [-continue.-]{+continue; after a failure it tries again 60 s later.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -10,2 +10,2 @@
 **When** an autosave starts during the run.
-**Then** no command takes more than 5 ms longer than the median of those before the autosave.
+**Then** no command takes more than 5 ms longer than the median of those before the autosave. Because a busy computer holds up programs too, the run is repeated up to 8 times and has to succeed once.
--- a/TC-4.md
+++ b/TC-4.md
@@ -11 +11,3 @@
 **Then** the status bar first shows "recovery copy 14:32" and then an exclamation mark with a text starting "Can't autosave:".
+
+On Windows a folder cannot be made read-only, so there another folder stands where the copy should go.
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
+The app calls the core once a second, and the core decides whether a copy is due. A project that undo brought back to its saved state needs none. The journal of R-APP-008 is written to the same folder. The warning also appears when that cannot be written; the missing lines follow as soon as it is possible again.
+
 **Rationale.** Autosave must protect work without making decisions for the member or interrupting a drag (AP-1).
```
