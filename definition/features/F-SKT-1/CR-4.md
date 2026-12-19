---
id: F-SKT-1.CR-4
target: F-SKT-1
kind: revision
version: 0.8.0
date: 2026-12-18
issue: "#257"
summary: "SRC-40 (#257): a click or a box beside a selected sketch, on anything that is not a part, keeps it selected and shown; only another pick, Shift+click, Esc or the lists end it (AC10)"
from: 37d4d2bc2eb0
to: 9c83d2379bb6
---

## Clauses

@ meta.source
- [SRC-38, SRC-15#p10, SRC-15#p14, SRC-15#p23, SRC-15#p45, SRC-16#p12, SRC-18#p19, SRC-20#p6, SRC-23#p8, SRC-27#p6, SRC-27#p8, SRC-37]
+ [SRC-40, SRC-38, SRC-15#p10, SRC-15#p14, SRC-15#p23, SRC-15#p45, SRC-16#p12, SRC-18#p19, SRC-20#p6, SRC-23#p8, SRC-27#p6, SRC-27#p8, SRC-37]
@ AC10 edit
~ Clicking a finished sketch where the 3D view shows it keeps it selected and shown in [-place;-]{+place, and so does+} clicking {+or dragging a box +}beside [-it,-]{+it+} on [-nothing,-]{+anything that is not a part; it+} ends [-that-]{+only when something else is picked, it is Shift+clicked, Esc is pressed, or the sketch lists choose otherwise+} (UC-1). [-(SRC-38)-]{+(SRC-38, SRC-40)+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 
-Select a finished sketch, in the model tree or the Sketches tab, and the 3D view shows where it lies: its plane around its shapes, its shapes, and which way an extrude from it would go. You can see where the next step will happen before you choose it. Clicking the sketch where it is drawn keeps it selected, as clicking any other thing in the view does.
+Select a finished sketch, in the model tree or the Sketches tab, and the 3D view shows where it lies: its plane around its shapes, its shapes, and which way an extrude from it would go. You can see where the next step will happen before you choose it. Clicking the sketch where it is drawn keeps it selected, as clicking any other thing in the view does. A click or a box on empty space beside it keeps it too, so that a stray click does not lose it; pick something else, press Esc or Shift+click it to let it go.
 
```
