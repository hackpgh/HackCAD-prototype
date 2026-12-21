---
id: R-WOOD-013
title: Turning profile and revolved leg
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 13
source: [F-WOOD-5.C1, F-WOOD-5.C2, F-WOOD-5.C3, F-WOOD-5.AC1, F-WOOD-5.AC2]
constrained_by: [A-SOLV-1, A-EVAL-1, A-UI-1, A-REND-1, M-SKT-1]
design: [SCR-WOOD-06.E1, SCR-WOOD-06.E2, SCR-WOOD-06.E3, SCR-WOOD-06.E4, SCR-WOOD-06.E5, SCR-WOOD-06.S1, SCR-WOOD-06.S2, SCR-WOOD-06.S3, SCR-WOOD-06.I1, SCR-WOOD-06.I2, SCR-WOOD-06.A1, SCR-WOOD-06.I3]
requires: [R-WOOD-003]
hash: 94af6aaf44a7
pins: [specification@0.19.16]
---

C1: A-EVAL-1 MUST start a turning profile on a face of a square blank with a fixed centre line along the blank's axis, and on a plane through that axis.
C2: A-SOLV-1 MUST solve a diameter dimension as twice the distance from a point to the centre line, and a station as its distance along the line from the top end.
C3: A-REND-1 MUST draw the mirrored other half, dashed and faint, at every change of the sketch.
C4: A-EVAL-1 MUST revolve the closed half outline a full turn and keep only what lies inside the blank.
C5: A-EVAL-1 MUST keep the blank's square section above the given station and the revolved shape below it; an empty field turns the whole length.
C6: A-UI-1 MUST mark a diameter larger than the blank's side, an outline that crosses the centre line and an open outline, and disable Revolve leg until they are repaired.
C7: A-EVAL-1 MUST keep the link to the stock, and list the part with the size of its blank.
V1: The coffee table's leg has its five diameters at their stations, a square top and the right volume.
