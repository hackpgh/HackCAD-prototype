---
id: SCR-PARAM-02.CR-2
target: SCR-PARAM-02
kind: correction
version: 0.8.6
date: 2026-12-16
issue: "#22"
summary: "as built (#22): keys of a new row, order and groups in the menu, what stays when the panel closes; only Variants and the links to profiles still wait"
pins: [definition@0.4.3]
from: 7e5b1995f868
to: bb6ebd43f1a9
---

## Clauses

@ E2 edit
~ Suggestion list | matching parameters with their values, such as "wall 2 mm" | opens on = or the first letter; {+names that begin with the letters come first, then those that contain them; +}↑ ↓ choose, Tab or Enter [-inserts-]{+inserts; one that only contains the letters has to be chosen with ↓ first; the list moves with the field and never covers it+}
@ E4 edit
~ Purple value | name = value for a single parameter; the formula with its value otherwise | shown when the field is not being edited; [-hover-]{+half a second of hovering+} shows the parameter's other [-uses-]{+uses, and a click on one goes there; a double-click changes the parameter+}
@ S1 edit
~ state valid: → the result is [-shown and-]{+shown;+} the [-model-]{+drawing of a sketch+} previews it
@ S2 replace
- state new name: → DLG-PARAM-01
+ state new name: → Enter opens DLG-PARAM-01; leaving the field makes nothing: red border, "r_side is not a parameter yet. Press Enter to make it, or pick another name"
@ I1 edit
~ Enter accepts; Esc{+ closes the list, then+} restores the former text; Tab accepts and moves to the next [-field-]{+field; a refused text stays, and its reason shows on Enter or on leaving+}
@ I2 replace
- right-click: Make parameter, Use one parameter, Show uses
+ right-click, the Menu key or Shift+F10: Make parameter…, Change r_corner… (all its uses), Show uses ▸; an entry that cannot be used is disabled and says why; Use one parameter is on the sizes of a sketch (SCR-SKETCH-04.E7)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The one control for numbers, used in every panel, label and table of the app.
+
+Built so far (#22): the fields of the Parameters panel, the fields at the pointer in a sketch, the small dialog that changes a size, and the question for a new name. The extrude, the fillet and the other features have no dialog yet; they get this field with theirs. Until then only the drawing previews a value while it is typed, not the model.
```
