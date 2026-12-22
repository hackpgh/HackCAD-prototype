---
id: R-XCH-013.CR-3
target: R-XCH-013
kind: editorial
version: 0.20.18
date: 2026-12-22
issue: "#320"
summary: "audit (#320): coverage notes on test cases for modules tested only indirectly"
from: 1057c983a0dc
to: c8fb531df962
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -11 +11,3 @@
 **Then** the same label is Score, the profile is "HackPGH laser", and the file had that label on SCORE.
+
+Coverage note (audit #320): `src/shell/cutting_job.cpp`, which takes the contours and writes the file for the dialog, has no test of its own; `tests/shell/cutting_dialog_test.cpp` reaches it only through the dialog.
```
