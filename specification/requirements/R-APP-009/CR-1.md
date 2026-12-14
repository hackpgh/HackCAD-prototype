---
id: R-APP-009.CR-1
target: R-APP-009
kind: clarification
version: 0.4.4
date: 2026-12-14
issue: 7
summary: "as built (#7): what counts as rounded, its mark, and the exact millimetres on hover"
from: d7c2342f001e
to: 83ff84fa580e
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Each project shows lengths in millimetres, inch fractions or decimal inches. This is only a way of showing them: changing it never changes a stored length. Fractions are rounded to the nearest 1/32 and reduced (`1 3/8`). Decimal inches have 3 places. Millimetres have at most 2 places, or 3 in machining projects, without trailing zeros (the 2 is assumed). When the shown text is not exact, the value is marked as rounded, and the rounded text is never saved. Resting the pointer on a length shows it in the other system. The unit can be changed from the status bar and undone.
+**Requirement.** Each project shows lengths in millimetres, inch fractions or decimal inches. This is only a way of showing them: changing it never changes a stored length. Fractions are rounded to the nearest 1/32 and reduced (`1 3/8`). Decimal inches have 3 places. Millimetres have at most 2 places, or 3 in machining projects, without trailing zeros (the 2 is assumed). When the shown text is not exact, the value is marked as rounded, and the rounded text is never saved. A difference below a millionth of a micrometre does not count as rounding, because that is only how computers store numbers. Resting the pointer on a length shows it in the other system; when the millimetre text itself is rounded, the exact millimetres are shown there too. The mark for a rounded value is `≈`. The unit can be changed from the status bar and undone.
 
```
