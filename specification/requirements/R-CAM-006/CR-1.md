---
id: R-CAM-006.CR-1
target: R-CAM-006
kind: correction
version: pending
date: 2026-12-28
issue: "#91"
summary: "as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are"
from: 1b9068bdf2cc
to: a568db8cbdb5
---

## Clauses

@ C8 insert after C7
+ A-CAM-1 MUST take what a cut asks of its bit (the narrowest place, an inside corner, a hole, a screw head with its angle, or a line width) from the operation, where a member types it until the shapes of the model give it.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: A member says what the cut asks
+verifies: [C5, C8]
+---
+
+**Runner.** Qt Test (shell)
+
+**Given** a job without shapes to cut, and a 1/4 in flat bit in the space library.
+
+**When** a member types 3/4 in for the narrowest place and 1/2 in for the depth of a pocket.
+
+**Then** the bit is recommended, and the reason names the 3/4 in.
--- a/prose.md
+++ b/prose.md
@@ -8,2 +8,3 @@
 - The toolpath engine must report "no suitable bit", with the size and type needed, when nothing qualifies, and must not recommend an unsuitable tool instead.
+- The toolpath engine must take what a cut asks of its bit (the narrowest place, an inside corner, a hole, a screw head with its angle, or a line width) from the operation, where a member types it until the shapes of the model give it.
 
```
