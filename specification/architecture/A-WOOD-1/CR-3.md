---
id: A-WOOD-1.CR-3
target: A-WOOD-1
kind: correction
version: pending
date: 2026-12-28
issue: "#82"
summary: "as built (#82): the choice, the order and the paper are kept with the project when the plans are exported (C6); a part that cannot be computed gets no page and is named (new C8, TC-4); what counts as a curved edge, templates ticked at first"
from: 2b0f6330483b
to: 14c52d02758a
---

## Clauses

@ P5 replace
- provides: plan set — the pages of a printed plan in order
+ provides: plan set — the view `plan_set` with the sheets, their pages in order and the templates, and the command `set_plan_set` for the paper, the order and what is left out

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-The code is in the core modules `stock`, `joints`, `cabinets` and `assembly`, with the saw profiles in `saws` (A-PROF-1). Cabinets use the joints of the module `joints` and drawer slides from the library. The cut list, the order and the layout are in `stock` and are views that stand apart: they work on a snapshot in the background and can be stopped. Everything but the plans is built.
+The code is in the core modules `stock`, `joints`, `cabinets`, `assembly` and `plans`, with the saw profiles in `saws` (A-PROF-1). Cabinets use the joints of the module `joints` and drawer slides from the library. The cut list, the order and the layout are in `stock`, the pages of the plans in `plans`; they are views that stand apart: they work on a snapshot in the background and can be stopped. The shell puts the pages of the core on paper and into the PDF.
```
