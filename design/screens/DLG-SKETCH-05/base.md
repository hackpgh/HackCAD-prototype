---
id: DLG-SKETCH-05
title: Add or reference chooser
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-10]
satisfies: [F-SKT-10.AC3]
over: SCR-SKETCH-01
source: [SRC-15#p33, SRC-16#p7]
maturity: draft
hash: b9fc33e68d95
pins: [definition@0.2.0]
---

E1: Add to this sketch | "Copy the lines here to edit" with a preview in the sketch's own line style | adds ordinary lines
E2: Show as reference | "Line up with it, never part of this sketch" with a preview in violet dashes | adds a reference overlay
S1: state open: a sketch was dropped on the canvas, or picked in the panel with a sketch open → both choices at the drop point, neither preselected
I1: hovering a choice shows it in place
I2: Esc or a click elsewhere adds nothing
A1: focus starts on the question "How do you want to use this sketch?", and the arrow keys move between the two choices
<!-- file: prose.md -->
Neither choice is the default, because a wrong guess silently changes the part.
