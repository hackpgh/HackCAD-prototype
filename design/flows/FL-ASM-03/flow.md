---
id: FL-ASM-03
title: Position whole parts with constraints
status: active
version: 0.16.7
rev: 0
maturity: draft
area: ASM
serves: [F-ASM-4]
realizes: [UC-ASM-03]
hash: e2a4b5cbb3c4
pins: [definition@0.11.1]
---

N1: start "The member selects a part and clicks Position" [SCR-ASM-01] → N2
N2: action "The panel offers the constraints that fit the selection (SCR-ASM-04); the…" [SCR-ASM-04] → N3
N3: action "The member clicks the screen opening; the part moves to it and turns solid" → N4
N4: decision "the constraint contradicts another?" → N10 "yes" | N5 "no"
N5: action "For four buttons, the member picks Equal spacing and types one value" → N6
N6: action "The status block reads '6 placed · 2 free'; the member drags a free part" → N7
N7: decision "the part is only partly placed?" → N11 "yes" | N8 "no"
N8: decision "the part is placed?" → N12 "yes" | N9 "no"
N9: end "The constraints are stored with the parts and listed with each one"
N10: end "the conflict card names both in words, and nothing moves"
N11: end "it moves along its arrows only"
N12: end "it does not move, and the hint bar says what is holding it"
