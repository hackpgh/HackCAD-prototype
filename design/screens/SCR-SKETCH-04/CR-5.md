---
id: SCR-SKETCH-04.CR-5
target: SCR-SKETCH-04
kind: revision
version: 0.11.0
date: 2026-12-18
issue: 239
summary: "SRC-38 (#239): already sized (S6) and already given (S7) picks, and what their click does (I7)"
pins: [definition@0.5.1]
from: 4d154b00ad6b
to: 2f6922674a34
---

## Clauses

@ meta.satisfies
- [F-SKT-8.AC1, F-SKT-8.AC2, F-SKT-8.AC3, F-SKT-8.AC5, F-SKT-8.AC6, F-SKT-8.AC7]
+ [F-SKT-8.AC10, F-SKT-8.AC11, F-SKT-8.AC1, F-SKT-8.AC2, F-SKT-8.AC3, F-SKT-8.AC5, F-SKT-8.AC6, F-SKT-8.AC7]
@ meta.source
- [SRC-15#p40, SRC-15#p41, SRC-16#p33, SRC-18#p9, SRC-18#p10, SRC-18#p11, SRC-18#p12, SRC-18#p13, SRC-18#p33]
+ [SRC-38, SRC-15#p40, SRC-15#p41, SRC-16#p33, SRC-18#p9, SRC-18#p10, SRC-18#p11, SRC-18#p12, SRC-18#p13, SRC-18#p33]
@ S6 insert after S5
+ state already sized: the picked items already have a size of the kind the mouse points at (the same length, distance, diameter or radius, or the angle between the same two lines) → no ghost; that size's label is lit as on hover and the hint bar says "Width already has a size, 105. Click to change it"
@ S7 insert after S6
+ state already given: the other sizes and rules already decide the value the ghost would set → the ghost is grey with its value in brackets, "(105)", and the hint bar says "The other sizes give 105 already, so this one would only measure"
@ I7 insert after I6
+ a click in S6 opens E3 on the size that is there and adds none; a click in S7 places a reference, S3, with no value field; neither opens DLG-SKETCH-03, which stays for a typed value the shape cannot take, a rule added later, Make driving and a changed parameter

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 A field that opens after placing holds the present value with its unit, so Enter alone keeps it. One that opens on a double-click holds what was typed before. "Make parameter" and "Use one parameter" still ask in their own dialogs (DLG-PARAM-01), as a new name needs more than a value.
+
+A size is never placed twice (SRC-38). Before the click the tool knows whether the picked items already carry that size (S6), and whether the other sizes already decide it (S7): the first offers the size that is there to change, the second places a reference that only measures, as AC4 of F-SKT-8 needs for a rear height. So placing a size never opens the conflict card; it is left for the clashes a pick cannot foresee.
```
