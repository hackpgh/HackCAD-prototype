---
id: SCR-ELEC-02.CR-4
target: SCR-ELEC-02
kind: correction
version: pending
date: 2026-12-30
issue: "#128"
summary: "The view switcher, Split and the first schematic as built: a click on a view shows it alone with the board of its kind opened last, Split puts a second view beside it, extra copper is marked, and the schematic is read-only with dots only at joins (#128)"
pins: [definition@0.12.4]
from: e1c45120f67a
to: d30cd1113573
---

## Clauses

@ E1 edit
~ View switcher | Board · Breadboard · Schematic | as in [-SCR-ELEC-01.-]{+SCR-ELEC-01;+} [-Not-]{+without+} [-built-]{+a+} [-yet-]{+milled+} [-(#128)-]{+board the view reads "There is no circuit board to mill yet." with the button "Add board"+}
@ E16 edit
~ Board to 3D | [-on-]{+at+} the [-strip-]{+right+} [-above-]{+of+} the [-board-]{+view switcher+} | shows the board as a solid with component bodies, and lists parts without a known height
@ S10 insert after S9
+ state extra copper: a trace or a via joins pins that the netlist keeps apart → it has a red outline and the marker "Extra connection"; nothing is removed

## Files

(none)
