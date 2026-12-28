---
id: R-WOOD-015
title: Inlay pocket and insert
status: active
version: pending
rev: 1
page: REQ.WOOD
slot: reqs
order: 15
source: [F-WOOD-6.C1, F-WOOD-6.C2, F-WOOD-6.C3, F-WOOD-6.AC1, F-WOOD-6.AC2, F-WOOD-6.AC3]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1]
design: [SCR-WOOD-07.E1, SCR-WOOD-07.E2, SCR-WOOD-07.E3, SCR-WOOD-07.E4, SCR-WOOD-07.E5, SCR-WOOD-07.E6, SCR-WOOD-07.E7, SCR-WOOD-07.E8, SCR-WOOD-07.E9, SCR-WOOD-07.I1, SCR-WOOD-07.I2, SCR-WOOD-07.S1, SCR-WOOD-07.S2, SCR-WOOD-07.S3, SCR-WOOD-07.A1]
requires: [R-WOOD-002, R-FAB-001]
hash: d38dae66b8c0
pins: [specification@0.21.3]
refs: [A-EVAL-1, A-UI-1, R-FEAT-027]
---

C1: A-EVAL-1 MUST make from one closed shape on a face a pocket of the given depth, 1/8 in by default, and an insert body from the chosen stock, as one history feature.
C2: A-EVAL-1 MUST make the insert smaller than the pocket on every side by the fit: Tight 0.002 in, Standard 0.005 in, Loose 0.010 in; Standard is the default and the number can be changed.
C3: A-EVAL-1 MUST round the inside corners of the pocket, and the outside corners of the insert that go into them, to the radius of the smallest bit, and do the same for the insert's inside corners and the pocket's outside ones.
C4: A-EVAL-1 MUST choose as smallest bit the largest straight bit from 1/4, 1/8 and 1/16 in diameter that reaches every part of the shape, where a tip that loses less than 3/8 in of its length counts as a corner, and let the member choose another.
C5: A-EVAL-1 MUST mark the parts of the shape that the chosen bit cannot reach.
C6: A-EVAL-1 MUST give the insert the thickness of its stock, at least the pocket's depth, the process cnc, and the pocket the operation type pocket.
C7: A-EVAL-1 MUST update both bodies when the shape, its place or the fit changes.
C8: A-UI-1 MUST show each fit by its word and its number, show the bit and the corner it leaves on hover of the radius, and refuse an open shape with its gap marked.
C9: A-EVAL-1 MUST take the closed shape from a sketch or from an SVG or DXF drawing that is put on a flat face at an exact width (R-FEAT-027).
V1: The compass rose gives a 1/8 in pocket and an insert 0.005 in smaller on each side with R1/16 corners in both, and both follow the shape.
