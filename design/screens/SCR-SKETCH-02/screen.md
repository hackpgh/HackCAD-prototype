---
id: SCR-SKETCH-02
title: Constraints list
status: active
version: 0.17.4
rev: 10
area: SKETCH
serves: [F-SKT-3, F-APP-6 (E7 I3), F-SKT-2 (E8 E10 S5 S6 S8 S9 S10 I4 I7 I8), F-SKT-10 (E9 S7 I5 I6)]
satisfies: [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC6, F-SKT-3.AC8, F-APP-6.AC3, F-SKT-2.AC7, F-SKT-2.AC8, F-SKT-2.AC10, F-SKT-10.AC4, F-SKT-10.AC5, F-SKT-10.AC6, F-SKT-2.AC11]
source: [SRC-44, SRC-41, SRC-38, SRC-15#p40, SRC-18#p7]
maturity: draft
hash: 722881afe67f
pins: [definition@0.12.4, design@0.17.4]
refs: [DLG-SKETCH-02, DLG-SKETCH-03, SCR-MODEL-01, SCR-PARAM-02, SCR-SKETCH-01]
---

E1: Panel title | "Constraints" with the number of rules | in the right panel while a sketch is open
E2: Group heading | the selected item in plain words, such as "Top edge" | with nothing selected, groups follow the sketch's shapes
E3: Rule row | a sentence such as "Top edge is horizontal" or "Corners A are equal" with the rule's glyph | hover highlights the geometry it ties together as SCR-SKETCH-01.S11 shows it, and the row takes the hover background; click selects the rule
E4: Eye button | per row | hides or shows the rule's glyph; the rule stays in force
E5: Bin button | per row | removes the rule; the freed geometry turns blue
E6: Reference row | a measured value in grey brackets, such as "Rear height (4.96)" | listed last in its group
E7: Name field | the open sketch's name | at the top of the right panel, above E1 and any shape section (E8), labelled "Name"; renames the sketch as SCR-MODEL-01.I6 does (I3)
E8: Polygon section | the selected polygon's number of sides, width and angle | between E7 and E1, only while one polygon is selected (a side, or all of its sides) and no tool is on: heading "Polygon", then "Sides" (3 to 64, with − and + buttons) "Width" (corner to corner, a number, a parameter or a formula as SCR-PARAM-02 takes it) and "Angle" (of its first corner, from the sketch's x axis, anticlockwise, taken in the same way), with the button "Turn" after it (I4, I7)
E9: References section | the heading "References" and a row for each sketch shown as a reference in the open one: its name, a Hide or Show button and a "⋯" button | above E1, below E8; only while the open sketch shows a reference; "⋯" opens the menu of I5
E10: Pattern section | the pattern of the selected shapes | below E8 and above E9, only while shapes of one pattern are selected, an original or a copy, and no tool is on: heading "Pattern 1 · × 12", then "Kind" (Linear or Circular); for Linear "Along" (Horizontal, Vertical, a line of the sketch or Pick a line…), "Count" and "Spacing", the checkbox "Second direction" and, while it is on, the same three again; for Circular "Around" (Origin of the sketch, a point of the sketch or Pick a point…), "Count" and "Angle", 360° at first; below them the buttons "Break all links" and "Remove copies"; the count includes the original, and Count, Spacing and Angle take a number, a parameter or a formula as SCR-PARAM-02 does
S1: state empty: the sketch has no rules → "No rules yet · Draw a shape and obvious rules are added for you"
S2: state no rules for the selection: → "Nothing holds this yet" and the button Show valid constraints, which opens DLG-SKETCH-02
S3: state conflict: a row clashes → the row is red with a warning triangle and opens DLG-SKETCH-03 on click
S4: state derived: an automatic or corner rule → the row names its source, such as "Corners A (top) equal · R = r_corner", and its bin asks in the Corners panel instead
S5: state sides refused: a number of sides outside 3 to 64, or not whole → "A polygon has 3 to 64 sides" under the field; the polygon does not change
S6: state rules dropped: a smaller number of sides took away sides that had rules → a line under the fields says "2 rules on the removed sides were removed" until the next selection
S7: state source lost: the sketch that a reference shows was deleted → its row in E9 reads "Case openings · source lost", its lines stay as they were last seen, still violet and dashed, and of its menu Move, Turn and Mirror are grey
S8: state angle held: a rule such as "Line 1 is horizontal" already sets which way the polygon points → Angle shows the angle in grey and takes no typing, Turn is grey, and a line under them names the rule in the words of its row in E3: "Held by: Line 1 is horizontal"; removing that rule makes both available; a corner that only lies on a locked point leaves both available, and an angle that would take it off the point is refused (S9)
S9: state angle refused: an angle outside 0° to less than 360°, or one the other rules do not allow → the reason under Angle, such as "The polygon can't turn to 20° around its centre", with the rule in the way; the polygon does not change
S10: state pattern value refused: a count that is not a whole number from 1 to 1000, a spacing of 0, or a value that puts copies exactly on their originals → the reason under the field or the section, and the pattern does not change; when a parameter comes to such a value, the pattern keeps the last count it had, the section shows the reason, and "× n" in the canvas takes the colour of a conflict
I1: selecting geometry in the canvas filters the list; clicking a row selects in the canvas
I2: Delete removes the selected rule; undo brings it back
I3: in E7, Enter or leaving the field keeps a valid name as one undo step, Esc puts the old name back; an empty or taken name shows its reason under the field (SCR-MODEL-01.S6)
I4: in E8, Enter, leaving the field or a − or + click redraws the polygon at once with the new number of sides or width, around the same centre and with its first corner at the same angle, as one undo step; rules on the sides that remain stay (S6)
I5: "⋯" in E9, or a right-click on a line of the reference in the canvas, opens Copy into sketch, Move reference, Turn reference 90°, Mirror reference, Hide reference (or Show reference) and Remove reference; with some of its lines selected in the canvas also Copy the selected lines into sketch; each is one undo step
I6: Move reference lets the pointer carry the reference by its point nearest to the click; it snaps to points of the sketch's own shapes and to the origin; R turns it by 90°, M mirrors it, a click or Enter places it and Esc leaves it where it was; the hint row reads "Click where the reference goes · R turns it, M mirrors it · Esc leaves it where it was"
I7: in E8, Enter or leaving Angle turns the polygon at once about its centre to the angle typed, keeping its centre, width and sides, as one undo step, and the angle is then a size that holds it, listed among its rules; Enter on the angle shown holds it there, leaving the field unchanged does not; Turn turns it by half the angle between two corners, 30° for a hexagon, which changes a corner at the top into a flat side; Turn polygon… in the right-click menu of a polygon's side selects the polygon and puts the cursor in Angle
I8: in E10, Enter, leaving a field or a choice changes the pattern at once as one undo step; Pick a line… and Pick a point… wait for one click in the canvas and Esc keeps what the pattern has; a copy that remains after a change of the count stays the same shape for the rules and features that use it; Break all links makes every copy a shape of its own, and Remove copies takes the copies away and leaves the originals
A1: rows are a list with the sentence as the accessible name, and "fights another rule" after it in a conflict; the eye reads "Hide mark" or "Show mark" and the bin "Remove rule"; the arrow keys move through the list, Enter chooses a row and Delete removes its rule; in E9 the buttons read "Hide reference Case openings", "Show reference Case openings" and "More for reference Case openings"
