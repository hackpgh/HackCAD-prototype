---
id: A-LIB-1.CR-4
target: A-LIB-1
kind: revision
version: pending
date: 2026-12-26
issue: "#73"
summary: "as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel"
from: dd036f9046d1
to: 8e0570cfcc10
---

## Clauses

@ P6 replace
- provides: stock items — lumber, sheet, bar and tube with nominal and actual sizes
+ provides: stock items — lumber and sheet goods with nominal and actual sizes, built in, of the space and of the member, through `hc_load_stock` and `hc_change_stock_library`; bar and tube later

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -9 +9,3 @@
 A text that is about to be saved, sent or published is read in one place, `space_files::sendable_part()` (`space_files.h`, #357): it reads the part and then refuses what may not be put in a library, so that what may be sent is stated once.
+
+**Stock.** Lumber and sheet goods are entries of data, not parametric parts (`src/core/stock/library.h`, #73): a table in `data/stock`, then the files in `stock` of the space folder and of the member's own, each replacing only what it names. The space folder is read on a thread of its own for at most two seconds, with a local copy to fall back on.
```
