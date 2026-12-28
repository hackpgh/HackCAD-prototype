---
id: R-MACH-002.CR-1
target: R-MACH-002
kind: correction
version: pending
date: 2026-12-28
issue: "#85"
summary: "as built (#85): tolerances are kept as deviations beside the settings of a feature; which sizes take none; the table of fits names its source; own values, unknown side and sizes that leave the table"
from: 42b338240ed8
to: 9d86b4148492
---

## Clauses

@ meta.design
- [SCR-MACH-02.E1, SCR-MACH-02.E2, SCR-MACH-02.S2, SCR-MACH-02.I3]
+ [SCR-MACH-02.E1, SCR-MACH-02.E2, SCR-MACH-02.S2, SCR-MACH-02.I3, SCR-DRAW-01.E7]
@ C1 edit
~ A-DOC-1 MUST store on any driving sketch or feature dimension{+ that is a length or an angle+} one tolerance: none, ± value, upper and lower deviation, two limits, or a fit code.
@ C8 insert after C7
+ A-DOC-1 MUST refuse a tolerance, with the reason, on a number without a unit, the size of a thread, a dimension that only measures, and a hole whose size follows the part that goes in.
@ C9 insert after C8
+ A-DRW-1 MUST refuse a tolerance of its own on a sheet dimension that comes from the model, and say that the size in the model takes it.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: Sizes without a tolerance
+verifies: [C8, C9]
+---
+
+GoogleTest.
+
+**Given** a part with a pattern, a thread, a measuring sketch dimension and a hole made for a part that goes in, and an imported dimension on a sheet,
+**when** each of them is given ±0.1,
+**then** each is refused with its own reason, and the document stays as it was.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
-**Requirement.** A dimension can have no tolerance, a ± value, separate plus and minus values, two limits, or a fit code. HackCAD always shows the smallest and largest size that result. The model itself keeps the plain size. If that size changes later, the plus and minus values stay; limits typed as two sizes are kept as their distance from the plain size. An upper limit below the lower one is refused. On drawings a tolerance looks like 22 ±0.05, or 22 with +0.02 above −0.01, or 22.05 above 21.95. It comes along when a dimension is imported, and can also be put on a dimension made on the sheet.
+**Requirement.** A length or an angle can have no tolerance, a ± value, separate plus and minus values, two limits, or a fit code. HackCAD always shows the smallest and largest size that result. The model itself keeps the plain size. If that size changes later, the plus and minus values stay; limits typed as two sizes are kept as their distance from the plain size. An upper limit below the lower one is refused. On drawings a tolerance looks like 22 ±0.05, or 22 with +0.02 above −0.01, or 22.05 above 21.95. It comes along when a dimension is imported, and can also be put on a dimension made on the sheet. A dimension that was imported takes its tolerance from the model only, so that the sheet and the model never say two things.
+
+Some sizes take none: a count, the size of a thread, a dimension that only measures, and a hole that follows the part put into it, whose fit is set with the hole. The refusal says which it is.
 
@@ -4,2 +6,4 @@
 
+**As built (#85).** The values are formulas, kept as deviations in the feature that has the size (M-FEAT-1.F11) or in the dimension of the sheet (M-DRW-1.F6). A formula that changes later so that the upper value falls below the lower is refused too. A dimension placed by hand on an edge of a view measures the drawing, so it does not show the tolerance of the model size behind that edge; import the dimension for that.
+
 **Verification.** GoogleTest for limits and texts, Qt Test for the panel.
```
