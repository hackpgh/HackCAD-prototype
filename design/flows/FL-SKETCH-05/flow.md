---
id: FL-SKETCH-05
title: An edge of a part is projected into a sketch
status: active
version: 0.8.11
rev: 0
maturity: draft
area: SKETCH
hash: 1bd65b88f9bd
serves: [F-SKT-6]
realizes: [UC-SKETCH-04]
source: [SRC-18#p18, SRC-22#p6, SRC-27#p6]
pins: [definition@0.4.5]
---

N1: start "Project is chosen on the sketch toolbar" [SCR-SKETCH-01] → N2
N2: decision "Edges of the part, or a part with named features?" → N3 "edges" | N4 "from part"
N3: action "Hover and click edges, or a face for all its edges" [SCR-SKETCH-01] → N5
N4: action "Click the part and tick its features by name" [DLG-SKETCH-04] → N5
N5: action "Each edge appears in dashed blue with a link mark" → N6
N6: decision "Is the source later lost?" → N7 "yes" | N8 "no"
N7: action "The lines stay, grey with a broken-link mark; the hint bar names them" → N8
N8: end "The sketch holds linked reference geometry"
