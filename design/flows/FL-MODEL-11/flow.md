---
id: FL-MODEL-11
title: Add a clip, hinge, spring or light window
status: active
version: 0.17.1
rev: 1
maturity: draft
area: MODEL
serves: [F-FEAT-12]
realizes: [UC-MODEL-12]
hash: c2b5a9b0f65d
pins: [definition@0.12.1]
refs: [SCR-MODEL-15]
---

N1: start "Click the Print features tool on the 3D-print toolbar" [SCR-MODEL-15] → N2
N2: action "Under Make, pick Snap fit, Living hinge, Spring or Diffuser" [SCR-MODEL-15] → N3
N3: action "The member picks the two bodies, or the edge of the opening" → N4
N4: action "The member checks the few values, which are filled in from the printer, and…" → N5
N5: decision "a section is thinner than the printer can make?" → N8 "yes" | N6 "no"
N6: decision "no test piece has been printed for this printer?" → N9 "yes" | N7 "no"
N7: end "Both bodies have matching geometry in one step"
N8: end "red ghost and 'Thinnest this printer can make is 0.4 mm'"
N9: end "Test fit beside Clearance opens the Fit tool to print test pieces"
