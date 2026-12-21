---
id: FL-MODEL-05
title: Reorder or switch off a step
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MODEL
serves: [F-HIST-1]
realizes: [UC-MODEL-05]
hash: 4dbfe849d77b
pins: [definition@0.11.1]
---

N1: start "The member right-clicks or drags a step in the History bar (SCR-MODEL-02)" [SCR-MODEL-02] → N2
N2: action "The member chooses Suppress; the step turns grey with a strike-through and…" → N3
N3: decision "later steps need the suppressed step?" → N8 "yes" | N4 "no"
N4: action "The member drags another step to a new place; a bar shows where it will land" → N5
N5: decision "the place is before something the step depends on?" → N9 "yes" | N6 "no"
N6: action "The member releases it; the part is rebuilt in the new order" → N7
N7: end "The new order or the suppressed state is stored in the project and can be…"
N8: end "they turn red, and the coach offers to switch it on again"
N9: end "the bar turns red and the hint bar says 'Fillet 2 needs an edge made by…"
