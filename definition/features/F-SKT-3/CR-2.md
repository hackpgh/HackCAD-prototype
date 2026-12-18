---
id: F-SKT-3.CR-2
target: F-SKT-3
kind: additive
version: 0.6.0
date: 2026-12-18
issue: 241
summary: "SRC-38 (#241): a hovered rule's geometry stands out at a glance, in every theme and without colour (AC8)"
from: 9e26275347f2
to: 9985707fd253
---

## Clauses

@ meta.source
- [SRC-15#p14, SRC-15#p15, SRC-15#p40, SRC-18#p6, SRC-18#p7, SRC-18#p8, SRC-18#p9, SRC-37]
+ [SRC-38, SRC-15#p14, SRC-15#p15, SRC-15#p40, SRC-18#p6, SRC-18#p7, SRC-18#p8, SRC-18#p9, SRC-37]
@ AC8 insert after AC7
+ Pointing at a rule, in the list or at its mark, makes the geometry it ties together stand out from the rest of the sketch at a glance, in every theme and without colour, and pointing away returns the sketch as it was (UC-2). (SRC-38)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 Zoomed far out, a sketch with many rules turns into a heap of overlapping marks. The marks then give way: those whose geometry is too small on screen to read are left out, nothing is drawn over another mark or label, and a line in the hint bar says how many are left out. The marks of rules that fight stay, and everything comes back as you zoom in. Leaving a mark out never changes a rule.
+
+Pointing at a rule shows what it holds: that geometry stands out clearly and the rest of the sketch steps back, so the member sees it at a glance (SRC-38).
```
