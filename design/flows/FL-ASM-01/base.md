---
id: FL-ASM-01
title: A dropped part proposes a joint
status: active
version: 0.1.0
rev: 0
maturity: draft
area: ASM
serves: [F-ASM-2]
realizes: [UC-ASM-01]
hash: 5818fb9ce48b
pins: [definition@0.2.0]
---

N1: start "Part dropped" [SCR-ASM-01] → N2
N2: decision "Matching shaft, hole or face nearby?" → N3 "yes" | N7 "no"
N3: action "Preview the most likely joint" → N4
N4: decision "Enter, Tab or Escape?" → N5 "Enter" | N6 "Tab" | N7 "Escape"
N5: decision "Footprint mode with missing holes?" → N8 "yes" | N9 "no"
N6: decision "Another suggestion left?" → N3 "yes" | N7 "no"
N7: end "Part stays where it was dropped, not joined"
N8: action "Cut the missing holes into the host" → N9
N9: end "Joint added"
<!-- file: prose.md -->
Escape keeps the part. Undo removes the joint and any holes that were cut, in one step.
