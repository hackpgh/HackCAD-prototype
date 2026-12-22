---
id: R-LIB-003.CR-1
target: R-LIB-003
kind: correction
version: 0.20.11
date: 2026-12-21
issue: "#55"
summary: "as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template)"
from: 7e7fc618b487
to: 29384de6cfa8
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -12,2 +12,2 @@
 
-**Then** each has an axis and a seat connector, and the part does not overlap the block afterwards, except the press fit of magnet and bearing.
+**Then** each has an axis and a seat connector at its origin, and the part does not overlap the block cut by its footprint, except the heat-set insert, whose hole is smaller than it for the plastic it melts.
```
