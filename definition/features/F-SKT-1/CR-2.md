---
id: F-SKT-1.CR-2
target: F-SKT-1
kind: additive
version: 0.6.0
date: 2026-12-18
issue: 240
summary: "SRC-38 (#240): clicking a sketch where the view shows it keeps it selected (AC10)"
from: 6ffd6c84b0f3
to: 20385fb421c7
---

## Clauses

@ meta.source
- [SRC-15#p10, SRC-15#p14, SRC-15#p23, SRC-15#p45, SRC-16#p12, SRC-18#p19, SRC-20#p6, SRC-23#p8, SRC-27#p6, SRC-27#p8, SRC-37]
+ [SRC-38, SRC-15#p10, SRC-15#p14, SRC-15#p23, SRC-15#p45, SRC-16#p12, SRC-18#p19, SRC-20#p6, SRC-23#p8, SRC-27#p6, SRC-27#p8, SRC-37]
@ AC10 insert after AC8
+ Clicking a finished sketch where the 3D view shows it keeps it selected and shown in place; clicking beside it, on nothing, ends that (UC-1). (SRC-38)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 
-Select a finished sketch, in the model tree or the Sketches tab, and the 3D view shows where it lies: its plane around its shapes, its shapes, and which way an extrude from it would go. You can see where the next step will happen before you choose it.
+Select a finished sketch, in the model tree or the Sketches tab, and the 3D view shows where it lies: its plane around its shapes, its shapes, and which way an extrude from it would go. You can see where the next step will happen before you choose it. Clicking the sketch where it is drawn keeps it selected, as clicking any other thing in the view does.
 
```
