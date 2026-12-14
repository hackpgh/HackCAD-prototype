---
id: UXR-SHELL-003.CR-1
target: UXR-SHELL-003
kind: revision
version: 0.2.0
date: 2026-12-14
summary: Measure gets Shift+M (SRC-32)
pins: [definition@0.2.0]
from: fc2a88f7d994
to: 0a3d9d368eac
---

## Clauses

@ meta.serves
- [F-APP-5, F-TYPE-3]
+ [F-APP-5, F-TYPE-3, F-VIEW-7 (C2)]
@ meta.source
- [SRC-16#p34, SRC-16#p35, SRC-15#p35, SRC-18#p18, SRC-18#p19]
+ [SRC-16#p34, SRC-16#p35, SRC-15#p35, SRC-18#p18, SRC-18#p19, SRC-18#p28, SRC-32]
@ C2 edit
~ Outside a sketch the keys MUST be: S sketch, E extrude or push-pull, R revolve, F fillet, C chamfer, H hole, P pattern, I insert part, M joint, D dimension, V split view, B status block, G guided mode, O projection, {+Shift+M measure, +}1 to 7 standard views, W wire and J make jumper (Electronics).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-The sources give some letters two meanings: M is Joint in the UX design and Measure in the reference guide, and Space, O, R and C differ inside a sketch. This map follows the UX design outside sketches and leaves the letters inside a sketch to the sketch design. Measure has no shortcut here.
+The sources give some letters two meanings: M is Joint in the UX design and Measure in the reference guide, and Space, O, R and C differ inside a sketch. This map follows the UX design outside sketches and leaves the letters inside a sketch to the sketch design. M stays with Joint, and Measure gets Shift+M (assumed), so that no key has two meanings outside a sketch.
```
