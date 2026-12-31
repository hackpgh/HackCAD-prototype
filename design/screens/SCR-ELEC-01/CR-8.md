---
id: SCR-ELEC-01.CR-8
target: SCR-ELEC-01
kind: correction
version: pending
date: 2026-12-30
issue: "#128"
summary: "The view switcher, Split and the first schematic as built: a click on a view shows it alone with the board of its kind opened last, Split puts a second view beside it, extra copper is marked, and the schematic is read-only with dots only at joins (#128)"
pins: [definition@0.12.4]
from: abd6f26786f2
to: 2c87ea6bb530
---

## Clauses

@ E1 edit
~ View switcher | Board · Breadboard · Schematic | top left of the viewport; the current view is [-filled;-]{+filled,+} [-Split-]{+and a click+} shows [-any-]{+that+} [-two-]{+view+} [-side-]{+alone,+} [-by-]{+with+} [-side.-]{+the+} [-Not-]{+board+} [-built-]{+of+} [-yet-]{+its+} [-(#128)-]{+kind that was open last; "Split" shows a second view beside it; over each view stand its name and a line that says what it is for+}
@ E16 edit
~ Back to 3D | — | [-in-]{+at+} the [-strip-]{+right+} of the [-view;-]{+view switcher;+} closes the [-board-]{+views of the circuit+} and shows the model again; the board stays in the model tree
@ S9 insert after S8
+ state no breadboard: Breadboard is chosen and the project has none → "There is no breadboard or proto board yet." with the button "Add board"
@ S10 insert after S9
+ state two boards: a board stands beside this one → the tools change one of them, and "Edit here" over the other makes that one the board to change
@ S11 insert after S10
+ state selected in another view: a part, net or connection was clicked in any view → it lights up in every open view and in the tree, and the panel Circuit lists its connections and its places; a part that this board does not have reads, for example, "Breadboard: D1 is not on this board"

## Files

(none)
