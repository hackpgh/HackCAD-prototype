---
id: R-WOOD-003.CR-3
target: R-WOOD-003
kind: clarification
version: 0.21.3
date: 2026-12-27
issue: "#371"
summary: "specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses"
from: d554a0cddb7a
to: 56b9d03d2921
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: The step opened again
+verifies: [C8]
+---
+
+Qt Test. Automated: shell test `viewport_stock_cut_test.aCutOpenedAgain`; the saw kept on the step is not tested.
+
+**Given** a part cut 10 in * 2 by 14 in with its grain along the length,
+**when** its step is opened again, the grain is set along the width and the change is accepted,
+**then** the fields show what was typed, the change applies, and the part's finished length is still 20 in.
```
