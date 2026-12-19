---
id: SCR-SKETCH-02
title: Constraints list
status: active
version: 0.11.0
rev: 3
area: SKETCH
serves: [F-SKT-3]
satisfies: [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6, F-SKT-3.AC8]
source: [SRC-38, SRC-15#p40, SRC-18#p7]
maturity: draft
hash: 31717c134587
pins: [definition@0.8.1, design@0.13.4]
refs: [DLG-SKETCH-02, DLG-SKETCH-03, SCR-SKETCH-01]
---

E1: Panel title | "Constraints" with the number of rules | in the right panel while a sketch is open
E2: Group heading | the selected item in plain words, such as "Top edge" | with nothing selected, groups follow the sketch's shapes
E3: Rule row | a sentence such as "Top edge is horizontal" or "Corners A are equal" with the rule's glyph | hover highlights the geometry it ties together as SCR-SKETCH-01.S11 shows it, and the row takes the hover background; click selects the rule
E4: Eye button | per row | hides or shows the rule's glyph; the rule stays in force
E5: Bin button | per row | removes the rule; the freed geometry turns blue
E6: Reference row | a measured value in grey brackets, such as "Rear height (4.96)" | listed last in its group
S1: state empty: the sketch has no rules → "No rules yet · Draw a shape and obvious rules are added for you"
S2: state no rules for the selection: → "Nothing holds this yet" and the button Show valid constraints, which opens DLG-SKETCH-02
S3: state conflict: a row clashes → the row is red with a warning triangle and opens DLG-SKETCH-03 on click
S4: state derived: an automatic or corner rule → the row names its source, such as "Corners A (top) equal · R = r_corner", and its bin asks in the Corners panel instead
I1: selecting geometry in the canvas filters the list; clicking a row selects in the canvas
I2: Delete removes the selected rule; undo brings it back
A1: rows are a list with the sentence as the accessible name, and "fights another rule" after it in a conflict; the eye reads "Hide mark" or "Show mark" and the bin "Remove rule"; the arrow keys move through the list, Enter chooses a row and Delete removes its rule
