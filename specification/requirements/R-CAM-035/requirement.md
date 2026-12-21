---
id: R-CAM-035
title: Isolation cuts around copper
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 35
source: [F-CAM-8.C1, F-CAM-8.C2, F-CAM-8.AC3, F-CAM-8.AC5]
constrained_by: [A-CAM-1, A-XCH-1, A-ELEC-1]
design: [SCR-CAM-05.E1, SCR-CAM-05.E3, SCR-CAM-05.E4, SCR-CAM-05.S1, SCR-CAM-05.A1]
requires: [R-CAM-014]
hash: 3230cc079277
pins: [specification@0.20.9]
---

C1: A-CAM-1 MUST accept copper, hole and outline layers from a board, or from imported SVG or DXF files assigned to those roles.
C2: A-CAM-1 MUST report an open outline by layer and place.
C3: A-CAM-1 MUST work out the width of one pass as tip width + 2 x depth x tan(angle / 2).
C4: A-CAM-1 MUST cut the first pass so that its inner edge follows the copper, and further passes outwards with the chosen overlap, so that n passes clear w + (n - 1) x w x (1 - overlap); the defaults are 3 passes and 50%.
C5: A-CAM-1 MUST NOT remove copper that belongs to a trace or pad by more than 0.02 mm.
C6: A-CAM-1 MUST mark every gap between different nets that is narrower than one pass, with both widths.
C7: A-CAM-1 MUST leave such a gap uncut.
C8: A-CAM-1 MUST treat it as a finding that blocks posting.
C9: A-CAM-1 MUST offer an owned bit, or a smaller depth down to the copper's thickness plus 0.03 mm, that would fit the narrowest gap, if there is one.
C10: A-CAM-1 MUST refuse a depth less than the copper's thickness (0.035 mm by default) or greater than 0.5 mm.
V1: After isolation, every net is separated from its neighbours in the simulation, or the gap is named.
