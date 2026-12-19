---
id: R-APP-029.CR-1
target: R-APP-029
kind: clarification
version: 0.19.2
date: 2026-12-19
issue: "#264"
summary: "as built (#264): the Name field of Properties is built; a part is selected when its row alone is chosen in the tree, no field while a tool is on, a refused name left keeps its reason"
from: 4b188cb9b92f
to: a8fb6a2b9b84
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** Qt Test on the panel with the model tree beside it.
+
+**As built (#264).** A part counts as selected (C1) when its row alone is chosen in the model tree; a click on a body in the view or on a step row selects that step, so the field then names the step. While a tool is on, the panel shows the tool's fields and no Name field. The field stands above the panel's heading, which still names the selection, and above the Corners panel of an open sketch. When a refused or empty name is left, the old name comes back and the reason stays under the field until something is typed.
```
