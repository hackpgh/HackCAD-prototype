---
id: SCR-PARAM-02
title: Value field
status: active
version: 0.8.6
rev: 2
area: PARAM
serves: [F-PRM-1]
satisfies: [F-PRM-1.AC3, F-PRM-1.AC4, F-PRM-1.AC5]
source: [SRC-15#p39, SRC-16#p6, SRC-16#p10, SRC-18#p5, SRC-18#p11]
maturity: draft
hash: bb6ebd43f1a9
pins: [definition@0.4.3]
refs: [DLG-PARAM-01, SCR-SKETCH-04]
---

E1: Text | a number, a number with a unit, or a formula; a leading = is optional when a formula is typed | the typed text is kept and shown again when the field is opened
E2: Suggestion list | matching parameters with their values, such as "wall 2 mm" | opens on = or the first letter; names that begin with the letters come first, then those that contain them; ↑ ↓ choose, Tab or Enter inserts; one that only contains the letters has to be chosen with ↓ first; the list moves with the field and never covers it
E3: Result | the worked-out value after a formula, such as "= 85 mm" | updates while typing
E4: Purple value | name = value for a single parameter; the formula with its value otherwise | shown when the field is not being edited; half a second of hovering shows the parameter's other uses, and a click on one goes there; a double-click changes the parameter
E5: Other unit | the value in the other unit system | on hover
S1: state valid: → the result is shown; the drawing of a sketch previews it
S2: state new name: → Enter opens DLG-PARAM-01; leaving the field makes nothing: red border, "r_side is not a parameter yet. Press Enter to make it, or pick another name"
S3: state loop: → red border, "This goes round in a circle: a → b → a"
S4: state wrong kind: → red border, for example "This needs a length, but the formula gives an angle"
S5: state cannot read: → red border with the place marked, "I don't understand this after 'wall *'"
S6: state reference: the value is measured → grey in brackets, read-only
I1: Enter accepts; Esc closes the list, then restores the former text; Tab accepts and moves to the next field; a refused text stays, and its reason shows on Enter or on leaving
I2: right-click, the Menu key or Shift+F10: Make parameter…, Change r_corner… (all its uses), Show uses ▸; an entry that cannot be used is disabled and says why; Use one parameter is on the sizes of a sketch (SCR-SKETCH-04.E7)
A1: the error text is tied to the field and read out; purple values are announced as "from parameter wall"
