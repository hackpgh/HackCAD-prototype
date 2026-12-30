---
id: FL-ASM-01
title: A dropped part proposes a joint
status: active
version: 0.17.4
rev: 1
maturity: draft
area: ASM
serves: [F-ASM-2]
realizes: [UC-ASM-01]
hash: f1ac7399aa39
pins: [definition@0.12.4]
refs: [SCR-ASM-01]
---

N1: start "Part dropped" [SCR-ASM-01] → N2
N2: decision "Matching shaft, hole or face nearby?" → N3 "yes" | N7 "no"
N3: action "Show the most likely way to seat the part, always as a fixed joint" → N4
N4: decision "Enter, Tab or Escape?" → N5 "Enter" | N6 "Tab" | N7 "Escape"
N5: decision "Footprint mode with missing holes? (not built yet, #331; until then → N9)" → N8 "yes" | N9 "no"
N6: decision "Another suggestion left?" → N3 "yes" | N7 "no"
N7: end "Part stays where it was dropped, not joined"
N8: action "Cut the missing holes into the host (not built yet, #331)" → N9
N9: end "Joint added"
