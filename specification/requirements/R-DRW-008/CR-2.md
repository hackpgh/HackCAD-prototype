---
id: R-DRW-008.CR-2
target: R-DRW-008
kind: clarification
version: 0.21.1
date: 2026-12-25
issue: 354
summary: Test case for one table per flat view; source of the origin and tag criterion (#354)
from: 5da26d786058
to: 60e8bc79193a
---

## Clauses

@ meta.source
- [F-DRW-3.C1, F-DRW-3.C2, F-DRW-3.AC1, F-DRW-3.AC2]
+ [F-DRW-3.C1, F-DRW-3.C2, F-DRW-3.AC1, F-DRW-3.AC2, F-DRW-3.AC4]

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: One table for a flat view
+verifies: [C8]
+---
+
+GoogleTest, `tests/core/hole_table_test.cpp` (`HoleTable.whichHolesFaceAView`).
+
+**Given** a plate whose top view has a hole table,
+**when** a second table is asked for that view, and the view is then removed,
+**then** the second is refused with "This view has a hole table already" and the table goes with the view. The refusal for a section, a detail and an isometric view has no test yet.
```
