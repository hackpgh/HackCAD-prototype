---
id: F-SKT-8.CR-3
target: F-SKT-8
kind: additive
version: 0.6.0
date: 2026-12-18
issue: 239
summary: "SRC-38 (#239): never a second size where the sketch has one or its other sizes give it (C8, AC10, AC11, N3)"
from: 42485f56135e
to: 2febd312499d
---

## Clauses

@ meta.source
- [SRC-15#p15, SRC-15#p16, SRC-15#p25, SRC-15#p40, SRC-15#p41, SRC-18#p9, SRC-18#p10, SRC-18#p11, SRC-18#p12, SRC-18#p13, SRC-18#p16, SRC-18#p17, SRC-20#p7, SRC-23#p8]
+ [SRC-38, SRC-15#p15, SRC-15#p16, SRC-15#p25, SRC-15#p40, SRC-15#p41, SRC-18#p9, SRC-18#p10, SRC-18#p11, SRC-18#p12, SRC-18#p13, SRC-18#p16, SRC-18#p17, SRC-20#p7, SRC-23#p8]
@ C8 insert after C7
+ Must: never add a second size that the sketch already has, or one that its other sizes and rules already give; the member is offered the size that is there to change, or a size that only measures, before anything is placed (SRC-38).
@ AC10 insert after AC9
+ Dimensioning a line that already has a length of 105 adds no size: the 105 is offered for a new value instead, and the conflict card does not open (UC-1). (SRC-38)
@ AC11 insert after AC10
+ On a rectangle whose width is set on its top edge, dimensioning the bottom edge shows the width in brackets before the click, the click adds it as a size that only measures, and the conflict card does not open (UC-1). (SRC-38)
@ N3 insert after N2
+ The conflict card (F-SKT-5) stays for the clashes that no pick can foresee: a typed value the shape cannot take, a rule added to sized geometry, a size that only measures made driving, a changed parameter.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 Dimensions are drawn as on a technical drawing: outside the shape, stacked so they never overlap, with equal features dimensioned once. Beginners see names with values ("r_corner = R12"). Experienced members can switch to plain drafting text, and drawings always use it.
+
+A shape that already has a size is not given a second one (SRC-38). Picking a line that already has its length offers that length to change, and a size that the other sizes already decide is shown in brackets before it is placed and only measures. So the Dimension tool itself never sets up a clash; the conflict card is left for the clashes that only a typed value or a new rule can make.
```
