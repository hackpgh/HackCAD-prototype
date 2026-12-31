---
id: R-ASM-010.CR-4
target: R-ASM-010
kind: correction
version: pending
date: 2026-12-31
issue: 123
summary: "as built (#123): cables and cable chains are in the parts list"
from: 1462d2d9cf5e
to: 8ff693d2b669
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -10,3 +10,3 @@
 
-**Rationale.** The sources group by how parts are obtained (SRC-27#p24), and one list serves the whole project (SRC-19#p26). The number of rows is assumed. A body always has a process (R-FAB-001), so there is no group for parts without one. Cables do not exist yet (#123). The tree of the Model tab has its own filter for one process (R-FAB-004). One count for all lists was added in #418: before, only this list followed the placings, and a member who placed a leg four times bought wood for one.
+**Rationale.** The sources group by how parts are obtained (SRC-27#p24), and one list serves the whole project (SRC-19#p26). The number of rows is assumed. A body always has a process (R-FAB-001), so there is no group for parts without one. Cables and cable chains stand under Buy with the length to buy (R-ELEC-037). The tree of the Model tab has its own filter for one process (R-FAB-004). One count for all lists was added in #418: before, only this list followed the placings, and a member who placed a leg four times bought wood for one.
 
```
