---
id: R-FEAT-031.CR-1
target: R-FEAT-031
kind: revision
version: 0.20.17
date: 2026-12-22
issue: "#136"
summary: "as built (#136): one Print features tool with a Make choice; snap fit gains Thickness and a shared Clearance row; hinge gap measured with a material note; spring gains Pressed and Show; Test fit opens the Fit tool; diffuser, S4 and dragging not built; snap strain is a step value; spring default turns and travel"
from: 81bde08ff456
to: a259b83fe6a6
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** Measurements and refusals.
+
+**As built (#136).** The step is `living_hinge` (`add_living_hinge`, `edit_living_hinge`). Too small a gap fails with "The gap must be at least … mm for the hinge to fold shut."; too thin a strip with "Thinnest this printer can make is … mm."
```
