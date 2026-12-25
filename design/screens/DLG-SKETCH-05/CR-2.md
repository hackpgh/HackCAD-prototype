---
id: DLG-SKETCH-05.CR-2
target: DLG-SKETCH-05
kind: revision
version: pending
date: 2026-12-24
issue: "#62"
summary: "as built (#62): the References section, dragging a card onto the canvas, refused and lost references"
pins: [definition@0.11.2]
from: a24817f45637
to: a5e4e1044d97
---

## Clauses

@ S1 edit
~ state open: a sketch{+ card+} was dropped on the [-canvas,-]{+canvas+} [-or-]{+of+} [-picked-]{+an+} [-in the panel with a-]{+open+} sketch[- open-] → both choices at the drop point, neither [-preselected-]{+preselected; the buttons of SCR-SKETCH-06.E4 are the same two choices and do not open this dialog+}
@ S2 insert after S1
+ state reference refused: the dropped sketch cannot be shown as a reference (SCR-SKETCH-06.S5) → E2 is grey and its line says why, such as "Case openings is built from this sketch"; E1 stays
@ I2 replace
- Esc or a click elsewhere adds nothing
+ Esc or a click elsewhere closes it and adds nothing, and that click does nothing else in the canvas; it also closes when the open sketch changes, by undo for example

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Neither choice is the default, because a wrong guess silently changes the part.
+
+The card has the question as its title and no Cancel button: leaving it is what Cancel would do. The preview lies where the sketch would come in, which is where it lies in the project and not where the card was dropped, so hovering is also how that place is seen before choosing.
```
