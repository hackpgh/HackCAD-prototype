---
id: DLG-SKETCH-05
title: Add or reference chooser
status: active
version: pending
rev: 2
area: SKETCH
serves: [F-SKT-10]
satisfies: [F-SKT-10.AC3]
over: SCR-SKETCH-01
source: [SRC-15#p33, SRC-16#p7]
maturity: draft
hash: a5e4e1044d97
pins: [definition@0.11.2]
refs: [SCR-SKETCH-06]
---

E1: Add to this sketch | "Copy the lines here to edit" with a preview in the sketch's own line style | adds ordinary lines
E2: Show as reference | "Line up with it, never part of this sketch" with a preview in violet dashes | adds a reference overlay
S1: state open: a sketch card was dropped on the canvas of an open sketch → both choices at the drop point, neither preselected; the buttons of SCR-SKETCH-06.E4 are the same two choices and do not open this dialog
S2: state reference refused: the dropped sketch cannot be shown as a reference (SCR-SKETCH-06.S5) → E2 is grey and its line says why, such as "Case openings is built from this sketch"; E1 stays
I1: hovering a choice shows it in place
I2: Esc or a click elsewhere closes it and adds nothing, and that click does nothing else in the canvas; it also closes when the open sketch changes, by undo for example
A1: focus starts on the question "How do you want to use this sketch?", and the arrow keys move between the two choices
