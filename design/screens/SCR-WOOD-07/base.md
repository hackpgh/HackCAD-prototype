---
id: SCR-WOOD-07
title: Inlay
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-6]
satisfies: [F-WOOD-6.AC1, F-WOOD-6.AC2, F-WOOD-6.AC3]
source: [SRC-15#p27, SRC-26#p15]
hash: 3054ca52c997
pins: [definition@0.2.0]
---

E1: Pocket depth | — | "1/8 in"
E2: Insert stock | stocks at least as thick as the pocket | "Maple 1/8 in"
E3: Fit | — | "Tight (glue-in)", "Standard", "Loose" with the number per side beside it
E4: Minimum inside radius | the shape and the bits | "1/16 in"; hover shows the bit and the corner it makes
E5: Preview | — | pocket and insert, corners that changed marked
S1: state open shape: → "The shape is not closed" with the gap marked
S2: state too fine: a part of the shape is narrower than the smallest bit → marked amber, "A 1/8 in bit can't reach here"
I1: entry: select a closed shape on a face ▸ "Inlay"
I2: OK → makes both parts in one step
A1: fit choices read their number
<!-- file: prose.md -->
Plain words for the fit, and a picture for the radius (UF-52).
