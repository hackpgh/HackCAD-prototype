---
id: F-SKT-1.CR-6
target: F-SKT-1
kind: additive
version: 0.11.0
date: 2026-12-20
issue: "#298"
summary: "axes stay visible while a sketch is open (C9, AC11); rulers and the sketch origin are F-SKT-12 (#298 #299 #300, SRC-43)"
from: b103efe4299f
to: c5c6c4f64875
---

## Clauses

@ meta.source
- [SRC-40, SRC-38, SRC-15#p10, SRC-15#p14, SRC-15#p23, SRC-15#p45, SRC-16#p12, SRC-18#p19, SRC-20#p6, SRC-23#p8, SRC-27#p6, SRC-27#p8, SRC-37]
+ [SRC-43, SRC-40, SRC-38, SRC-15#p10, SRC-15#p14, SRC-15#p23, SRC-15#p45, SRC-16#p12, SRC-18#p19, SRC-20#p6, SRC-23#p8, SRC-27#p6, SRC-27#p8, SRC-37]
@ C9 insert after C8
+ Must: keep the axes of the origin, and the sketch's own two axes, visible while a sketch is open, leaving out only the grey reference planes (SRC-43).
@ AC11 insert after AC10
+ With a sketch open on the Top, Front or Right plane, the X, Y and Z lines of the origin that lie in the plane and the sketch's own x and y stay drawn in their axis colours across the whole view, and no grey origin plane is drawn, whether the bodies are shown or hidden (UC-1). (SRC-43)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -9 +9,3 @@
 While drawing, the solid model can be hidden with one click and shown again with the next. The model still follows every change you make in the sketch, so it is up to date when it comes back.
+
+While a sketch is open the axes stay in the view: the red X, green Y and blue Z lines of the origin where they lie in the sketch's plane, and the sketch's own two axes through its origin. Only the grey reference planes are left out, so the picture is not crowded but you can always see where zero is.
```
