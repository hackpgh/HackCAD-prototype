---
id: R-DRW-004.CR-1
target: R-DRW-004
kind: revision
version: pending
date: 2026-12-25
issue: "#68"
summary: "as built (#68): a dimension whose edge is only likely the same keeps its last value and waits for the member (C8, TC-5)"
from: 2e11875fc2b0
to: 0c7332a20004
---

## Clauses

@ meta.design
- [SCR-DRAW-01.I2, SCR-DRAW-01.I8, SCR-DRAW-01.S3, SCR-DRAW-01.A1, UXR-DRAW-001]
+ [SCR-DRAW-01.I2, SCR-DRAW-01.I8, SCR-DRAW-01.S3, SCR-DRAW-01.S7, SCR-DRAW-01.A1, UXR-DRAW-001]
@ C8 insert after C7
+ A-DRW-1 MUST keep the last value of a dimension when only an edge like the one it measured is found, mark it and leave it out of exports as in C4, until the member accepts that edge, picks another or removes the dimension.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: A guess waits for a person
+verifies: [C8]
+---
+
+GoogleTest.
+
+**Given** a dimension of 60 on an edge that has another name now, on a plate that is 61 wide,
+**when** the sheet is read, and then the edge is accepted,
+**then** the dimension reads 60, marked and left out of exports, and after that 61 on the edge with its new name.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Click one straight edge for its length, a circle for its diameter, an arc for its radius, two parallel edges or two points for a distance, or two other edges for an angle. The value is that of the real part, at any scale. It stays attached to the same edge when the model changes. If that edge disappears, the dimension turns amber with its last value, and is left out of exports until the member picks another edge or removes it. Sheets always use the Standard style, with 3.5 mm text. Numbers are fractions to 1/32 in for woodworking, three decimals for machining, and up to two decimals in millimetres otherwise. Isometric views cannot be dimensioned, because lengths in them are not true.
+**Requirement.** Click one straight edge for its length, a circle for its diameter, an arc for its radius, two parallel edges or two points for a distance, or two other edges for an angle. The value is that of the real part, at any scale. It stays attached to the same edge when the model changes. If that edge disappears, the dimension turns amber with its last value, and is left out of exports until the member picks another edge or removes it. If the program finds only an edge that is like it, the dimension waits in the same way until the member says that it is still the one. Sheets always use the Standard style, with 3.5 mm text. Numbers are fractions to 1/32 in for woodworking, three decimals for machining, and up to two decimals in millimetres otherwise. Isometric views cannot be dimensioned, because lengths in them are not true.
 
```
