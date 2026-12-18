---
id: F-VIEW-1.CR-5
target: F-VIEW-1
kind: additive
version: 0.6.0
date: 2026-12-18
issue: 242
summary: "SRC-38 (#242): a grid on the ground plane in the project's units, on at first, can be turned off (C10, AC15)"
from: 8ca43940638e
to: 2cbfcb3385fc
---

## Clauses

@ meta.source
- [SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13, SRC-34, SRC-35, SRC-36]
+ [SRC-38, SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13, SRC-34, SRC-35, SRC-36]
@ C10 insert after C9
+ A grid on the ground plane gives a sense of the size of things at a glance, in the project's units, and can be turned off (SRC-38). Must.
@ AC15 insert after AC14
+ A new Woodworking project shows a grid on the ground (XY) plane and says how far apart its lines are, in inches; zoomed out, the lines grow further apart so they never crowd; the member can turn the grid off, and it is still off in the next project they open (UC-1). (SRC-38)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -9 +9,3 @@
 **View controls (SRC-35, SRC-36).** Words on the view controls were large and distracting, so they take little room; but a picture alone does not explain itself to a beginner, so each one says in plain words what it does.
+
+**A grid on the ground (SRC-38).** Without a reference, a newcomer cannot tell whether a sketch is the size of a coin or of a table. A light grid on the ground plane, spaced in the project's units, gives that at a glance. Like the other newcomer aids it is on at first and can be turned off.
```
