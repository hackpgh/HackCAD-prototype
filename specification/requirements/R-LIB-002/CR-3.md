---
id: R-LIB-002.CR-3
target: R-LIB-002
kind: correction
version: pending
date: 2026-12-22
issue: "#322"
summary: "as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes"
from: a7d44b8d2cd1
to: f2876ae588d7
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -14,2 +14,2 @@
 
-Coverage note (audit #320): `src/shell/library_parts.cpp`, the shell side of the C API of the library, has no test of its own; `tests/shell/library_rail_test.cpp` reaches it only through the rail.
+The rail is `tests/shell/library_rail_test.cpp`; the shell's reading of the library (`src/shell/library_parts.cpp`: parts, refused files, the search over shelves that are not shown, settings of a size and the picture) is `tests/shell/library_parts_test.cpp`.
```
