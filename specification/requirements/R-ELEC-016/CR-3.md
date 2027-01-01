---
id: R-ELEC-016.CR-3
target: R-ELEC-016
kind: correction
version: pending
date: 2027-01-01
issue: 125
summary: "as built (#125): a board linked from a file is not milled from here, for its copper is not known"
from: 810915da7b91
to: 3df4c8d14638
---

## Clauses

@ C10 insert after C9
+ A-CAM-3 MUST refuse a milling job, and every G-code file, for a board that is linked from a file (R-ELEC-020), because its copper is not known, and name the import of its copper layers as the way to mill it.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,9 @@
+---
+id: TC-5
+title: A linked board
+verifies: [C10]
+---
+GoogleTest.
+Given a board linked from KiCad, when its milling job is asked for, then it is refused and the import of copper layers is named, and no job is made.
+Given an ordinary job of its body, then no file is written, with the same reason.
+Given the milling job of a drawn board, when the linked board is chosen for it, then that is refused and the job stays as it was.
--- a/prose.md
+++ b/prose.md
@@ -12,2 +12,4 @@
 
+A board that is linked from KiCad or a STEP file is not milled from here, as HackCAD does not know its copper. Its copper layers can be imported as files instead.
+
 **Rationale.** SRC-21#p14 writes one file per tool change. SRC-16#p26 writes one file per side with pauses for the tool changes, which is enough on a machine that can change tools during a job; the other way stays for machines that cannot. An out-of-date job that could still be posted would mill the wrong board. Toolpaths, simulation and posting belong to the CAM requirements.
```
