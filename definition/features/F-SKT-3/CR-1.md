---
id: F-SKT-3.CR-1
target: F-SKT-3
kind: additive
version: 0.5.0
date: 2026-12-17
issue: "#228"
summary: "SRC-37 (#228 #229 #230): marks give way when the sketch is small on screen; a selected sketch shows where it lies; bodies can be hidden while sketching"
from: 1e5e08398046
to: 9e26275347f2
---

## Clauses

@ meta.source
- [SRC-15#p14, SRC-15#p15, SRC-15#p40, SRC-18#p6, SRC-18#p7, SRC-18#p8, SRC-18#p9]
+ [SRC-15#p14, SRC-15#p15, SRC-15#p40, SRC-18#p6, SRC-18#p7, SRC-18#p8, SRC-18#p9, SRC-37]
@ C7 insert after C6
+ Must: keep the marks and size labels readable when the sketch is shown small, by leaving out those that would crowd or cover one another, and bring them back when the member zooms in (SRC-37).
@ AC7 insert after AC6
+ Zoomed out until a sketch of 40 rules is about 150 px across, no mark or size label overlaps another; the marks of rules in conflict are still shown, the member is told how many marks are left out, and zooming back in shows every mark again, with every rule still in force (UC-2). (SRC-37)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 Free geometry is blue with open handles, and fully defined geometry is black with solid handles, so the state also reads without colour.
+
+Zoomed far out, a sketch with many rules turns into a heap of overlapping marks. The marks then give way: those whose geometry is too small on screen to read are left out, nothing is drawn over another mark or label, and a line in the hint bar says how many are left out. The marks of rules that fight stay, and everything comes back as you zoom in. Leaving a mark out never changes a rule.
```
