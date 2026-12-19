---
id: SCR-SKETCH-04
title: Dimension tool and labels
status: active
version: 0.12.5
rev: 6
area: SKETCH
serves: [F-SKT-8]
satisfies: [F-SKT-8.AC10, F-SKT-8.AC11, F-SKT-8.AC1, F-SKT-8.AC2, F-SKT-8.AC3, F-SKT-8.AC5, F-SKT-8.AC6, F-SKT-8.AC7]
source: [SRC-38, SRC-15#p40, SRC-15#p41, SRC-16#p33, SRC-18#p9, SRC-18#p10, SRC-18#p11, SRC-18#p12, SRC-18#p13, SRC-18#p33]
maturity: draft
hash: dfe77813c442
pins: [definition@0.7.0]
refs: [DLG-SKETCH-03, SCR-PARAM-02]
---

E1: Ghost dimension | follows the mouse after the first click | dashed lines, arrows and label of the kind it would place, with its present value; the hint bar names the kind and what else can be clicked
E2: Four angle labels | the four candidate angles between two lines | the one under the mouse is bold; a click places it
E3: Value field | opens on the placed label (SCR-PARAM-02) | accepts a number, a name or a formula
E4: Dimension label | Guided: a pill such as "r_corner = R12 mm"; Standard: plain text "R12" on a white halo, "2X R12" for an equal group | double-click edits; drag moves the label, also away from its line; its place beside the dimension is saved in the project
E5: = A tag | on the other members of an equal group, Guided only | hovering it highlights the group's dimension and all its tags, and the other way round
E6: Dimensions switch | Guided · Standard, two small buttons in the hint bar after the switch of the marks, while a sketch is open | changes every label at once, and the sketches opened afterwards; saved for this member
E7: Context menu on a label | Make parameter…, Use one parameter ▸, Change r_corner…, Change size…, Show uses ▸, Flip to 75°, Flip to 255°, Switch R / Ø, Make reference or Make driving, Remove | Flip, Switch and Change r_corner only where they apply; another entry that cannot be used is greyed and says why; each is one undo step
S1: state driving: a typed number → ink text, without a unit: "105"
S2: state parameter or formula: → purple "height = 105 mm", or purple "width / 2 = 52.5 mm"
S3: state reference: → grey value in brackets, "(42.5)"; not editable
S4: state conflict: → red with a warning triangle and DLG-SKETCH-03
S5: state invalid pick: the two items have no dimension → the hint bar says what to click instead
S6: state already sized: the picked items already have a size of the kind the mouse points at (the same length, distance, diameter or radius of the same circle, or the angle between the same two lines), driving or reference → no ghost; that size's label is lit as on hover and the hint bar says "Width already has a size, 105. Click to change it"
S7: state already given: the other sizes and rules already decide the value the ghost would set → the ghost is grey with its value in brackets, "(105)", and the hint bar says "The other sizes give 105 already, so this one would only measure"
I1: entry: D or Dimension; click one or two items, move the mouse to choose the kind, click to place, type the value
I2: while placing: A after one line measures the angle to the horizontal; L after an arc measures its length; a right-click switches R and Ø
I3: a distance to a slot goes to its centre line; Ctrl and a click on an edge of the slot, or an edge selected before the tool starts, measures to that edge (⌘ on a Mac)
I4: first use: Guided when guided mode is on, Standard when it is off
I5: Esc goes back one step at a time: the value field, what was clicked, the tool; a press elsewhere uses what is typed as Enter does, and a wrong value keeps the field open
I6: by keyboard: Tab goes from label to label, F2 types, Alt with an arrow key moves the label, the menu key opens its menu, Delete removes the dimension
I7: a click in S6 opens E3 on the size that is there and adds none, or says "This size is measured, so it can't be typed" when that size is a reference; a click in S7 places a reference, S3, with no value field; neither opens DLG-SKETCH-03, which stays for a typed value the shape cannot take, a rule added later, Make driving and a changed parameter
A1: labels are focusable in reading order and announce "Width, 105 millimetres, from parameter height"
