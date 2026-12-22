---
id: FL-ELEC-06
title: Check the circuit in another view
status: active
version: 0.16.7
rev: 0
maturity: draft
area: ELEC
serves: [F-ELEC-3]
realizes: [UC-ELEC-05]
hash: 4a46f575d4fa
pins: [definition@0.11.2, design@0.16.15]
---

N1: start "The member clicks another view in the switcher" [SCR-ELEC-01] → N2
N2: action "The member clicks Schematic; SCR-ELEC-03 shows the circuit with ANSI symbols" [SCR-ELEC-03] → N3
N3: decision "the project has no breadboard?" → N10 "yes" | N4 "no"
N4: action "The member selects R1; it lights up here, on the breadboard and in the tree" → N5
N5: decision "a view lacks a connection or has one too many?" → N11 "yes" | N6 "no"
N6: action "The member drags a symbol to tidy the drawing" → N7
N7: decision "the member tries to change a connection?" → N12 "yes" | N8 "no"
N8: action "The member clicks Split to see the schematic beside the board" → N9
N9: end "Nothing in the circuit has changed; symbol positions and the breadboard…"
N10: end "Show as breadboard draws one from the netlist; it is kept and can be tidied"
N11: end "a dashed line or an 'Extra connection' marker shows it"
N12: end "the hint bar says that the schematic is read-only"
