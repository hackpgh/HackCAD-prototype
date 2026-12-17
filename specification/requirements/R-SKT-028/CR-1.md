---
id: R-SKT-028.CR-1
target: R-SKT-028
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 7081699c09ef
to: f0cd6bdbc369
---

## Clauses

@ meta.source
- [F-SKT-8.C1]
+ [F-SKT-8.C1, F-SKT-8.AC8]
@ C9 insert after C8
+ A-UI-1 MUST accept in the value field of a size a number with a unit, a parameter name and a formula such as "=width/2", and open the same field on a double-click of the label of a placed size.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Names, formulas and units in the field
+verifies: [C9]
+---
+
+Framework: Qt Test; `ViewportDimensionTest::theUnitIsLeftOut`, `anAngleWithAName`, `aDoubleClickAndADrag` and `aWrongValueKeepsTheField`.
+
+**Given** an open sketch with a placed size, a parameter `face_angle` and a parameter `depth`.
+
+**When** a size is typed as "2 1/2", "=depth" and "=face_angle"; the label of a placed size is double-clicked; and a wrong text is typed.
+
+**Then** each valid text is accepted with the value that it gives (a fraction without a unit in the unit of the project); the double-click opens the field on the label; the wrong text keeps the field open and the size unchanged.
--- a/prose.md
+++ b/prose.md
@@ -17,2 +17,4 @@
 
+The field is the one value field of the app (R-PRM-006): "2 1/2 in", "=width/2" and a bare number in the unit of the project all arrive, and a text that is wrong keeps the field open with the reason under it.
+
 **Verification.** Each pick in the reference guide's table gives its dimension with the right value.
@@ -24 +26,2 @@
 - TC-5 (GoogleTest): Sizes above zero.
+- TC-6 (Qt Test): Names, formulas and units in the field.
```
