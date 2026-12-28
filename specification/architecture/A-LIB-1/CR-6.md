---
id: A-LIB-1.CR-6
target: A-LIB-1
kind: correction
version: pending
date: 2026-12-28
issue: "#84"
summary: "as built (#84): metal sizes from two dealers' lists with the alloys they name, the length in the properties of the tool Metal bar, metal kept out of the lists for wood"
from: 41979a273523
to: 64ca290b8a0d
---

## Clauses

@ P6 edit
~ provides: stock items — [-lumber and-]{+lumber,+} sheet goods{+ and metal in its shapes and alloys,+} with nominal and actual sizes, built in, of the space and of the member, through `hc_load_stock` and [-`hc_change_stock_library`; bar and tube later-]{+`hc_change_stock_library`+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -10,2 +10,2 @@
 
-**Stock.** Lumber and sheet goods are entries of data, not parametric parts (`src/core/stock/library.h`, #73): a table in `data/stock`, then the files in `stock` of the space folder and of the member's own, each replacing only what it names. The space folder is read on a thread of its own for at most two seconds, with a local copy to fall back on.
+**Stock.** Lumber, sheet goods and metal are entries of data, not parametric parts (`src/core/stock/library.h`, #73, #84): a table in `data/stock`, then the files in `stock` of the space folder and of the member's own, each replacing only what it names. The space folder is read on a thread of its own for at most two seconds, with a local copy to fall back on.
```
