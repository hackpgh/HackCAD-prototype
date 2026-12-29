---
id: R-CAM-001.CR-2
target: R-CAM-001
kind: correction
version: pending
date: 2026-12-28
issue: "#91"
summary: "as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are"
from: f270541182d6
to: 398321bd3725
---

## Clauses

@ C10 insert after C9
+ A-CAM-1 MUST store with a job the material when a member chose one, and each bit that its operations use, once, with its number and a copy of its data, so that the job knows its bits without the library.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: A job knows its bits without the library
+verifies: [C10]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** an operation with a bit from the library.
+
+**When** the library no longer has the bit.
+
+**Then** the job still has its number and all of its data, once for all operations that use it.
--- a/prose.md
+++ b/prose.md
@@ -9,2 +9,3 @@
 - The toolpath engine must refuse to delete the last setup of a job.
+- The toolpath engine must store with a job the material when a member chose one, and each bit that its operations use, once, with its number and a copy of its data, so that the job knows its bits without the library.
 
```
