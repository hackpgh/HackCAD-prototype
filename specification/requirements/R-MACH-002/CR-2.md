---
id: R-MACH-002.CR-2
target: R-MACH-002
kind: correction
version: pending
date: 2026-12-28
issue: 85
summary: "as built (#85): a parameter that makes a tolerance impossible is accepted and the tolerance keeps its last values; a formula on a sheet dimension is worked out once"
from: 9d86b4148492
to: b0fb70b91bca
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 
-**As built (#85).** The values are formulas, kept as deviations in the feature that has the size (M-FEAT-1.F11) or in the dimension of the sheet (M-DRW-1.F6). A formula that changes later so that the upper value falls below the lower is refused too. A dimension placed by hand on an edge of a view measures the drawing, so it does not show the tolerance of the model size behind that edge; import the dimension for that.
+**As built (#85).** The tolerance of a size in the model is kept as deviations in the feature that has the size (M-FEAT-1.F11), with the formulas of ± and of plus and minus values, which follow their parameters. If a parameter changes so that the values become impossible, such as an upper one below the lower, the change of the parameter is accepted and the tolerance keeps its last possible values without a message. The tolerance of a dimension made on the sheet is kept there (M-DRW-1.F6); a formula typed for it is worked out once and does not follow later. A dimension placed by hand on an edge of a view measures the drawing, so it does not show the tolerance of the model size behind that edge; import the dimension for that.
 
```
