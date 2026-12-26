---
id: FL-PARAM-03
title: Copy a set of parameters to another project
status: active
version: 0.16.7
rev: 0
maturity: draft
area: PARAM
serves: [F-PRM-2]
realizes: [UC-PARAM-03]
hash: c3d9c3d231bf
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "The member opens the group's menu in the Parameters panel" [SCR-PARAM-01] → N2
N2: action "Choose Copy set. The set is on the clipboard" → N3
N3: action "Open the other project and choose Paste set in its Parameters panel" → N4
N4: decision "the clipboard holds no set?" → N7 "yes" | N5 "no"
N5: action "Check the list of what will be added, and settle any name that exists already…" [DLG-PARAM-03] → N6
N6: end "The second project has its own copies. Changing one project does not change…"
N7: end "Paste set stays on, and a red line below the list says 'This isn't a set of…"
