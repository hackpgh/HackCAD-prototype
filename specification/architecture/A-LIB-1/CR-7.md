---
id: A-LIB-1.CR-7
target: A-LIB-1
kind: correction
version: pending
date: 2026-12-28
issue: 116
summary: "as built (#116): electronic parts for circuit boards"
from: 64ca290b8a0d
to: e7ef0fb897ee
---

## Clauses

@ P12 insert after P11
+ provides: electronic parts — pins, pads, silkscreen, holes, height and ports for a circuit board

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -10,2 +10,4 @@
 
+**Electronic parts.** A library file may have the member `electronic` (`src/core/library/electronic.h`, #116): what a circuit board needs to know of the part. The project keeps the same file, so pads and bodies stay as they were when the library changes. The word footprint means two things here: what a part cuts into its host, and the pads of an electronic part. The code calls the second pads.
+
 **Stock.** Lumber, sheet goods and metal are entries of data, not parametric parts (`src/core/stock/library.h`, #73, #84): a table in `data/stock`, then the files in `stock` of the space folder and of the member's own, each replacing only what it names. The space folder is read on a thread of its own for at most two seconds, with a local copy to fall back on.
```
