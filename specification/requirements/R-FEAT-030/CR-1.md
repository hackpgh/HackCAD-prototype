---
id: R-FEAT-030.CR-1
target: R-FEAT-030
kind: revision
version: 0.20.17
date: 2026-12-22
issue: "#136"
summary: "as built (#136): one Print features tool with a Make choice; snap fit gains Thickness and a shared Clearance row; hinge gap measured with a material note; spring gains Pressed and Show; Test fit opens the Fit tool; diffuser, S4 and dragging not built; snap strain is a step value; spring default turns and travel"
from: fcad5ee1be81
to: 618085fdc2fe
---

## Clauses

@ C3 edit
~ A-EVAL-1 MUST derive the hook's length from its thickness and overlap so that the bending strain, 1.5 × thickness × overlap ÷ length², is at most [-2%, or -]the [-value-]{+step's+} [-of-]{+strain,+} [-the-]{+2%+} [-material's-]{+by+} [-profile.-]{+default; a material profile does not set it yet.+}
@ C4 edit
~ A-EVAL-1 MUST return an error when the length needed does not fit into the body, and name the overlap that would [-fit.-]{+fit; the error is on the body with the catch, and the body with the hooks waits for it.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** Overlap check, gap and strain.
+
+**As built (#136).** The step is `snap_fit` (`add_snap_fit`, `edit_snap_fit`); hook width, thickness, overlap, clearance and strain are step values with the defaults above, the nozzle and slip fit come from the printer. Hooks are spread evenly along the shared edge; dragging them in the viewport is not built yet.
```
