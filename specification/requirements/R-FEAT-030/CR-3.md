---
id: R-FEAT-030.CR-3
target: R-FEAT-030
kind: correction
version: pending
date: 2026-12-22
issue: "#322"
summary: "as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes"
from: 119220e66482
to: aa1eb5cd8641
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -14,2 +14,2 @@
 
-Not tested directly in the shell: that one Undo of the panel removes the whole step; the walk covers it in the core.
+One Undo of the panel removes the whole step for a snap fit, a living hinge and a spring: `oneUndoTakesBackWholeStep` in the Qt Test, Redo brings it back; the walk covers it in the core as well.
```
