---
id: R-FEAT-032.CR-1
target: R-FEAT-032
kind: revision
version: 0.20.17
date: 2026-12-22
issue: "#136"
summary: "as built (#136): one Print features tool with a Make choice; snap fit gains Thickness and a shared Clearance row; hinge gap measured with a material note; spring gains Pressed and Show; Test fit opens the Fit tool; diffuser, S4 and dragging not built; snap strain is a step value; spring default turns and travel"
from: ec3375f8aaf6
to: 15c69bd3f4dc
---

## Clauses

@ C6 replace
- A-UI-1 MUST show the spring in its released and compressed position.
+ A-UI-1 MUST show the spring in its released or its compressed position, as the step's shown value says (released by default), with the moving body moved by the travel in the pressed direction (down, -z, by default).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** Geometry checks on the released and the compressed spring, and one print.
+
+**As built (#136).** The step is `spring` (`add_spring`, `edit_spring`); a travel must be given. The panel starts with 4 turns, as in TC-1, and 10 mm of travel: the documents give no defaults for these, so they are conservative choices of the build. The view `print_feature_sizes` gives the printer's nozzle, slip fit and print-in-place gap the panel suggests.
```
