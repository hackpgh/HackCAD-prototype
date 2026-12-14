---
id: SCR-SKETCH-04
title: Dimension tool and labels
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-8]
satisfies: [F-SKT-8.AC1, F-SKT-8.AC2, F-SKT-8.AC3, F-SKT-8.AC5, F-SKT-8.AC6, F-SKT-8.AC7]
source: [SRC-15#p40, SRC-15#p41, SRC-16#p33, SRC-18#p9, SRC-18#p10, SRC-18#p11, SRC-18#p12, SRC-18#p13, SRC-18#p33]
maturity: draft
hash: a75907c1f08c
pins: [definition@0.2.0]
---

E1: Ghost dimension | follows the mouse after the first click | shows the kind it would place and its present value
E2: Four angle labels | the four candidate angles between two lines | the one under the mouse is bold; a click places it
E3: Value field | opens on the placed label (SCR-PARAM-02) | accepts a number, a name or a formula
E4: Dimension label | Guided: a pill such as "r_corner = R12"; Standard: plain text "R12" | double-click edits; drag moves the label along its dimension line
E5: = A tag | on the other members of an equal group, Guided only | hovering it highlights the group's dimension and all its tags, and the other way round
E6: Dimensions switch | Guided · Standard, at the bottom left of the viewport | changes every label at once; saved for this member
E7: Context menu on a label | Flip to 75°, Flip to 255°, Switch R / Ø, Make parameter, Use one parameter, Make reference or Make driving, Remove | only the entries that apply
S1: state driving: a typed number → ink text
S2: state parameter or formula: → purple "height = 105", or purple "= width / 2" with its value
S3: state reference: → grey value in brackets, "(42.5)"; not editable
S4: state conflict: → red with a warning triangle and DLG-SKETCH-03
S5: state invalid pick: the two items have no dimension → the hint bar says what to click instead
I1: entry: D or Dimension; click one or two items, move the mouse to choose the kind, click to place, type the value
I2: while placing: A after one line measures the angle to the horizontal; L after an arc measures its length; a right-click switches R and Ø
I3: a distance to a slot goes to its centre line; clicking an edge of the slot measures to that edge
I4: first use: Guided when guided mode is on, Standard when it is off
A1: labels are focusable in reading order and announce "Width, 105 millimetres, from parameter height"
<!-- file: prose.md -->
Both styles use the same lines, arrows and places. Only the words change, so switching never moves anything.
