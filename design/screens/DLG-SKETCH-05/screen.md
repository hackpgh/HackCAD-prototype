---
id: DLG-SKETCH-05
title: Add or reference chooser
status: active
version: 0.17.0
rev: 4
area: SKETCH
serves: [F-SKT-10, F-SKT-13 (E3 S3 I3)]
satisfies: [F-SKT-10.AC3, F-SKT-13.AC5]
over: SCR-SKETCH-01
source: [SRC-44, SRC-15#p33, SRC-16#p7]
maturity: draft
hash: bdaeea4623c1
pins: [definition@0.12.1, design@0.17.1]
refs: [SCR-LIB-01, SCR-SKETCH-06]
---

E1: Add to this sketch | "Copy the lines here to edit" with a preview in the sketch's own line style | adds ordinary lines
E2: Show as reference | "Line up with it, never part of this sketch" with a preview in violet dashes | adds a reference overlay
E3: Seen from | Top, Front, Side, with a picture of the outline each, and the tick "With inner edges" | above the two choices, only for a library part (S3)
S1: state open: a sketch card was dropped on the canvas of an open sketch → both choices at the drop point, neither preselected; the buttons of SCR-SKETCH-06.E4 are the same two choices and do not open this dialog
S2: state reference refused: the dropped sketch cannot be shown as a reference (SCR-SKETCH-06.S5) → E2 is grey and its line says why, such as "Case openings is built from this sketch"; E1 stays
S3: state library part: a card of the library rail (SCR-LIB-01) was dropped on the canvas of an open sketch → the question reads "How do you want to use the shape of Hex nut (metric) M3?", E3 is shown with the side chosen last, and E1 and E2 are the same two choices, grey until the shape is made; where the view is too low for the whole card, as at 200 % in a small window, the previews of E1 and E2 are left out and their names and lines stay
I1: hovering a choice shows it in place
I2: Esc or a click elsewhere closes it and adds nothing, and that click does nothing else in the canvas; it also closes when the open sketch changes, by undo for example
I3: changing E3 changes both previews at once; choosing E1 or E2 for a library part puts the shape on the pointer to be placed (SCR-LIB-01.I5), starting at the drop point
A1: focus starts on the question "How do you want to use this sketch?", and the arrow keys move between the two choices
