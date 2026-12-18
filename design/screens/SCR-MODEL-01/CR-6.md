---
id: SCR-MODEL-01.CR-6
target: SCR-MODEL-01
kind: revision
version: 0.11.0
date: 2026-12-18
issue: 240
summary: "SRC-38 (#240): the drawn sketch takes the pointer: hover, click, Shift+click and double-click (I5); a click on it is not on empty space (I4)"
pins: [definition@0.5.1]
from: 77f989154937
to: f104872915d2
---

## Clauses

@ meta.serves
- [F-HIST-2 (E5 S3 S4), F-FEAT-6 (E1 E2), F-SKT-1 (E7 S5 I4)]
+ [F-HIST-2 (E5 S3 S4), F-FEAT-6 (E1 E2), F-SKT-1 (E7 S5 I4 I5)]
@ meta.satisfies
- [F-HIST-2.AC4, F-HIST-2.AC7, F-SKT-1.AC7]
+ [F-HIST-2.AC4, F-HIST-2.AC7, F-SKT-1.AC7, F-SKT-1.AC10]
@ meta.source
- [SRC-15#p34, SRC-15#p35, SRC-16#p4, SRC-16#p5, SRC-16#p14, SRC-37]
+ [SRC-38, SRC-15#p34, SRC-15#p35, SRC-16#p4, SRC-16#p5, SRC-16#p14, SRC-37]
@ I4 edit
~ a click on a sketch row of E1 or a sketch card of the Sketches tab selects that sketch (S5), and Shift+click adds another or takes a selected one out again, each with its own E7, in the model tree or the Sketches tab; at most two selected sketches are drawn at a time, a third is left out; a click on empty space, Esc or another selection ends [-it;-]{+it, and a click on E7 itself is not on empty space (I5);+} a double-click opens the sketch, which ends it.
@ I5 insert after I4
+ in the viewport, E7 of a selected sketch takes the pointer: its curves within 6 px, its filled regions and its label everywhere, its plane rectangle only where no body is under the pointer; hovering them draws the sketch's curves 3 px wide in the hover colour; a click selects that sketch alone and keeps it drawn, Shift+click takes it out of the selection, a double-click opens it; a body face that hides them (drawn dashed) takes the pointer first.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 A sketch is flat and has no body, so nothing in the view used to show where it is. Selecting one now draws it in place (E7): its plane around its shapes, its shapes, its axes, and an arrow for the side an extrude goes, so the member sees where the next step will happen before choosing it. The camera stays where it is, so the member sees the sketch in the model as they were looking at it.
+
+The drawn sketch answers the pointer (I5, SRC-38): a click on it used to fall through to the empty space behind and deselect it, which confused the developer. It takes only its own lines, fills and label, and the rest of its plane only where no body is, so the faces of the model can still be picked around and in front of it.
```
