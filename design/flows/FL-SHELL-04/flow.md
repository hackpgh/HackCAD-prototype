---
id: FL-SHELL-04
title: Choose a way to look
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
realizes: [UC-SHELL-04]
source: [SRC-18#p28, SRC-20#p13]
hash: d08a031fcaff
pins: [definition@0.10.1, design@0.15.4]
---

N1: start "Something is not in view" → N2
N2: decision "Where is it?" → N3 "another side" | N4 "inside, whole part" | N5 "inside, at one depth"
N3: action "Orbit, view cube or keys 1 to 7" [SCR-SHELL-06] → N8
N4: action "Display mode X-ray" [SCR-SHELL-06] → N8
N5: action "View ▸ Section, pick a plane" [SCR-SHELL-07] → N6
N6: decision "Does the plane cut the model?" → N7 "yes" | N5 "no"
N7: action "Drag the plane to the right depth" [SCR-SHELL-07] → N8
N8: end "In view and selectable"
