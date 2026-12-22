---
id: R-LIB-002.CR-2
target: R-LIB-002
kind: editorial
version: 0.20.18
date: 2026-12-22
issue: "#320"
summary: "audit (#320): coverage notes on test cases for modules tested only indirectly"
from: cb5ca568bc4b
to: a7d44b8d2cd1
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** each time the NEMA 17 stepper is in the list, first for the first two, with picture and "Motion"; its details show a source and the reminder.
+
+Coverage note (audit #320): `src/shell/library_parts.cpp`, the shell side of the C API of the library, has no test of its own; `tests/shell/library_rail_test.cpp` reaches it only through the rail.
```
