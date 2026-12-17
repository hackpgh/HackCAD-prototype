---
id: FL-MACH-01
title: Pattern steps
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MACH
serves: [F-MACH-5]
realizes: [UC-MACH-02]
hash: 2673e489fdb9
pins: [definition@0.4.5, design@0.8.11]
---

N1: start "Make pattern" [SCR-MACH-05] → N2
N2: action "Metal, mould and parting face" → N3
N3: decision "Red faces in Draft check?" → N4 "yes" | N5 "no"
N4: action "Add draft, or change the part" → N3
N5: action "Machining allowance" → N6
N6: action "Shrink" → N7
N7: decision "Holes across the pull?" → N8 "yes" | N9 "no"
N8: decision "Drill later or use a core?" → N9 "chosen"
N9: end "Print the pattern"
