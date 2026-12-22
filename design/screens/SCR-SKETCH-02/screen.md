---
id: SCR-SKETCH-02
title: Constraints list
status: active
version: 0.16.7
rev: 5
area: SKETCH
serves: [F-SKT-3, F-APP-6 (E7 I3), F-SKT-2 (E8 S5 S6 I4)]
satisfies: [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6, F-SKT-3.AC8, F-APP-6.AC3, F-SKT-2.AC8]
source: [SRC-41, SRC-38, SRC-15#p40, SRC-18#p7]
maturity: draft
hash: 1f38b099a960
pins: [definition@0.11.2, design@0.16.15]
refs: [DLG-SKETCH-02, DLG-SKETCH-03, SCR-MODEL-01, SCR-PARAM-02, SCR-SKETCH-01]
---

E1: Panel title | "Constraints" with the number of rules | in the right panel while a sketch is open
E2: Group heading | the selected item in plain words, such as "Top edge" | with nothing selected, groups follow the sketch's shapes
E3: Rule row | a sentence such as "Top edge is horizontal" or "Corners A are equal" with the rule's glyph | hover highlights the geometry it ties together as SCR-SKETCH-01.S11 shows it, and the row takes the hover background; click selects the rule
E4: Eye button | per row | hides or shows the rule's glyph; the rule stays in force
E5: Bin button | per row | removes the rule; the freed geometry turns blue
E6: Reference row | a measured value in grey brackets, such as "Rear height (4.96)" | listed last in its group
E7: Name field | the open sketch's name | at the top of the right panel, above E1 and any shape section (E8), labelled "Name"; renames the sketch as SCR-MODEL-01.I6 does (I3)
E8: Polygon section | the selected polygon's number of sides and width | between E7 and E1, only while one polygon is selected (a side, or all of its sides) and no tool is on: heading "Polygon", then "Sides" (3 to 64, with − and + buttons) and "Width" (corner to corner, a number, a parameter or a formula as SCR-PARAM-02 takes it) (I4)
S1: state empty: the sketch has no rules → "No rules yet · Draw a shape and obvious rules are added for you"
S2: state no rules for the selection: → "Nothing holds this yet" and the button Show valid constraints, which opens DLG-SKETCH-02
S3: state conflict: a row clashes → the row is red with a warning triangle and opens DLG-SKETCH-03 on click
S4: state derived: an automatic or corner rule → the row names its source, such as "Corners A (top) equal · R = r_corner", and its bin asks in the Corners panel instead
S5: state sides refused: a number of sides outside 3 to 64, or not whole → "A polygon has 3 to 64 sides" under the field; the polygon does not change
S6: state rules dropped: a smaller number of sides took away sides that had rules → a line under the fields says "2 rules on the removed sides were removed" until the next selection
I1: selecting geometry in the canvas filters the list; clicking a row selects in the canvas
I2: Delete removes the selected rule; undo brings it back
I3: in E7, Enter or leaving the field keeps a valid name as one undo step, Esc puts the old name back; an empty or taken name shows its reason under the field (SCR-MODEL-01.S6)
I4: in E8, Enter, leaving the field or a − or + click redraws the polygon at once with the new number of sides or width, around the same centre and with its first corner at the same angle, as one undo step; rules on the sides that remain stay (S6)
A1: rows are a list with the sentence as the accessible name, and "fights another rule" after it in a conflict; the eye reads "Hide mark" or "Show mark" and the bin "Remove rule"; the arrow keys move through the list, Enter chooses a row and Delete removes its rule
