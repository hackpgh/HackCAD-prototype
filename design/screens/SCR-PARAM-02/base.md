---
id: SCR-PARAM-02
title: Value field
status: active
version: 0.1.0
rev: 0
area: PARAM
serves: [F-PRM-1]
satisfies: [F-PRM-1.AC3, F-PRM-1.AC4, F-PRM-1.AC5]
source: [SRC-15#p39, SRC-16#p6, SRC-16#p10, SRC-18#p5, SRC-18#p11]
maturity: draft
hash: 087208834809
pins: [definition@0.2.0]
---

E1: Text | a number, a number with a unit, or a formula; a leading = is optional when a formula is typed | the typed text is kept and shown again when the field is opened
E2: Suggestion list | matching parameters with their values, such as "wall 2 mm" | opens on = or the first letter; ↑ ↓ choose, Tab or Enter inserts
E3: Result | the worked-out value after a formula, such as "= 85 mm" | updates while typing
E4: Purple value | name = value for a single parameter; the formula with its value otherwise | shown when the field is not being edited; hover shows the parameter's other uses
E5: Other unit | the value in the other unit system | on hover
S1: state valid: → the result is shown and the model previews it
S2: state new name: → DLG-PARAM-01
S3: state loop: → red border, "This goes round in a circle: a → b → a"
S4: state wrong kind: → red border, for example "This needs a length, but the formula gives an angle"
S5: state cannot read: → red border with the place marked, "I don't understand this after 'wall *'"
S6: state reference: the value is measured → grey in brackets, read-only
I1: Enter accepts; Esc restores the former text; Tab accepts and moves to the next field
I2: right-click: Make parameter, Use one parameter, Show uses
A1: the error text is tied to the field and read out; purple values are announced as "from parameter wall"
<!-- file: prose.md -->
The one control for numbers, used in every panel, label and table of the app.
