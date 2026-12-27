---
id: FL-WOOD-06
title: One project, several shops
status: active
version: 0.17.2
rev: 1
maturity: draft
area: WOOD
serves: [F-FAB-1]
realizes: [UC-WOOD-06]
hash: 020ee9bfbd32
pins: [definition@0.12.3, design@0.17.3]
refs: [SCR-WOOD-09]
---

N1: start "The member clicks the chip of a body" [SCR-WOOD-09] → N2
N2: action "On SCR-WOOD-09 the member chooses laser for the acrylic face" [SCR-WOOD-09] → N3
N3: action "The member filters the tree by print to check nothing is missing" → N4
N4: action "The member clicks File ▸ Export by process and reads the groups" → N5
N5: decision "a body is in the wrong group?" → N9 "yes" | N6 "no"
N6: action "The member clicks Export all" → N7
N7: decision "a group cannot be written?" → N10 "yes" | N8 "no"
N8: end "A folder with one folder per process"
N9: end "clicking its row selects it, and its chip can be changed there"
N10: end "the others are, and the message names the group and the reason"
