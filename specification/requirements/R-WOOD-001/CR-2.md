---
id: R-WOOD-001.CR-2
target: R-WOOD-001
kind: clarification
version: 0.21.3
date: 2026-12-27
issue: "#371"
summary: "specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses"
from: 07cdd43808c3
to: e677328b9f49
---

## Clauses

@ meta.source
- [F-WOOD-1.C1, F-WOOD-1.C2, F-WOOD-1.AC1]
+ [F-WOOD-1.C1, F-WOOD-1.C2, F-WOOD-1.AC1, F-WOOD-1.AC6]
@ C12 insert after C11
+ A-UI-1 MUST write a size of a stock as a fraction of an inch where it is a whole number of 1/32 in and with decimals where it is not, and show the decimal of a fraction on hover.

## Files

```diff
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,11 @@
+---
+id: TC-7
+title: Fractions and decimals
+verifies: [C12]
+---
+
+GoogleTest and Qt Test. Automated: core test `stock.sizes_are_written_as_fractions_only_when_they_are_ones`; shell test `stock_shelf_test.aCardShowsTheTrueSize` and `theProjectStock`.
+
+**Given** the lengths 23/32 in, 0.71 in, 1 1/2 in and 18 mm,
+**when** they are written for a project in inch fractions, and the last for one in mm,
+**then** they read "23/32 in", "0.71 in", "1 1/2 in" and "18 mm".
--- a/prose.md
+++ b/prose.md
@@ -14,2 +14,4 @@
 A space or a member can correct a size to match their supplier, or add a stock; the value below stays available, so Reset returns to it. The order is: built in, then the space, then the member's own. What is entered for the space goes in at once, unless the space has turned approval on; then only somebody who may approve can change it, and others keep the size in their own library. While the shared folder is away, the last copy of the space's sizes serves. Sizes must be above zero. Cards always show the true size under the name.
+
+A size is written as a fraction only when it is one: 23/32 in, but 0.71 in.
 
```
