---
id: FL-SHELL-09
title: Measure something in the model
status: active
version: 0.16.7
rev: 0
maturity: draft
area: SHELL
serves: [F-VIEW-7]
realizes: [UC-SHELL-11]
hash: 318203dd4a14
pins: [definition@0.11.1]
---

N1: start "The member wants to know a size, an angle or a gap" [SCR-SHELL-02] → N2
N2: action "The member starts Measure from the toolbar, View ▸ Measure, command search or…" [SCR-SHELL-10] → N3
N3: action "The member clicks a point, edge or face; its own size appears at once" → N4
N4: decision "the wanted face is hidden?" → N10 "yes" | N5 "no"
N5: action "The member clicks a second thing; the distance or angle between the two…" → N6
N6: decision "the two picks touch or overlap?" → N11 "yes" | N7 "no"
N7: action "The member copies the value, or clicks something else to start the next…" → N8
N8: action "The member presses Esc to finish" → N9
N9: end "The member has read the value; the project is unchanged"
N10: end "the member orbits or turns on a section or X-ray; the measurement stays on"
N11: end "the panel says 'Touching' or 'Overlapping', with distance 0"
