---
id: R-WOOD-007.CR-3
target: R-WOOD-007
kind: correction
version: pending
date: 2026-12-27
issue: "#81"
summary: "as built (#81): the cut list shows the note and the full length, on the screen, on paper and in the CSV file"
from: 1a65851e47e7
to: c1af159f2b48
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 
-**As built (#76).** The note and the full length come from the core: the view `joints` gives them for every part that got longer, and `stock_cuts` gives the note beside the finished size. The cut list itself (R-WOOD-016) does not exist yet and will show both; until then the note is written on the part in the view. Where the panel at the side is folded away, the line "8 joints · 4 parts got longer" stands at the bottom of the view.
+**As built (#76, #81).** The note and the full length come from the core: the view `joints` gives them for every part that got longer, `stock_cuts` gives the note beside the finished size, and the cut list (R-WOOD-016) shows both in the row of the part, on the screen, on paper and in the CSV file. Where the panel at the side is folded away, the line "8 joints · 4 parts got longer" stands at the bottom of the view.
 
```
