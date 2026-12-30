---
id: UXR-SHELL-002.CR-1
target: UXR-SHELL-002
kind: correction
version: pending
date: 2026-12-30
issue: "#352"
summary: "as built (#352): the edges of tick boxes, radio buttons and fields have at least 3:1 in every theme, with and without the focus"
pins: [definition@0.12.4]
from: 3924c0dc7499
to: 84968a739ca4
---

## Clauses

@ C5 insert after C4
+ The edge of an enabled tick box, radio button or field MUST have a contrast of at least 3:1 to the ground it stands on, in every theme, with and without the keyboard focus.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-Colour-blind members and printed screenshots must read the same as the colour screen. Purple text is always a parameter value; violet dashed lines are always a reference.
+Colour-blind members and printed screenshots must read the same as the colour screen. Purple text is always a parameter value; violet dashed lines are always a reference. An empty box or field is only its edge, so that edge is drawn stronger than the frames around groups of controls.
```
