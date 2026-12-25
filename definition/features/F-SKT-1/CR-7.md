---
id: F-SKT-1.CR-7
target: F-SKT-1
kind: additive
version: pending
date: 2026-12-25
issue: 337
summary: "Only the sketch can be picked while it is open, and its face is shown: C10, C11, AC12, AC13 (#337)"
from: c5c6c4f64875
to: 1c4ffa320851
---

## Clauses

@ meta.source
- [SRC-43, SRC-40, SRC-38, SRC-15#p10, SRC-15#p14, SRC-15#p23, SRC-15#p45, SRC-16#p12, SRC-18#p19, SRC-20#p6, SRC-23#p8, SRC-27#p6, SRC-27#p8, SRC-37]
+ [SRC-44, SRC-43, SRC-40, SRC-38, SRC-15#p10, SRC-15#p14, SRC-15#p23, SRC-15#p45, SRC-16#p12, SRC-18#p19, SRC-20#p6, SRC-23#p8, SRC-27#p6, SRC-27#p8, SRC-37]
@ C10 insert after C9
+ Must: let nothing but the sketch be picked while a sketch is open, except where a tool asks for an edge or a face of the model to refer to (SRC-44).
@ C11 insert after C10
+ Must: show which face the open sketch lies on, in a way that cannot be taken for a part of the sketch (SRC-44).
@ AC12 insert after AC11
+ With a sketch open on a face of a part and no tool on, clicking that face, another face, an edge or another part selects nothing on the model and changes nothing; while the tool that copies model edges is on, the same edges and faces can be picked, and after it ends they cannot (UC-1). (SRC-44)
@ AC13 insert after AC12
+ With a sketch open on a face, that face is tinted as a whole and the rest of the part is not; the sketch's shapes, its shaded regions and its references look the same as on an origin plane (UC-1). (SRC-44)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -11 +11,3 @@
 While a sketch is open the axes stay in the view: the red X, green Y and blue Z lines of the origin where they lie in the sketch's plane, and the sketch's own two axes through its origin. Only the grey reference planes are left out, so the picture is not crowded but you can always see where zero is.
+
+**Only the sketch can be picked (SRC-44).** While a sketch was open, a click beside its shapes could select a face of the part behind it, which means nothing there. Now the model is only a background while drawing: it can be seen, and it can be referred to with the tools made for that, but a click does not select it. The face the sketch lies on is tinted, so it is plain where one is drawing.
```
