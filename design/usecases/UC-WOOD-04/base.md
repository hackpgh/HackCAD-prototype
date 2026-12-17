---
id: UC-WOOD-04
title: Inlay a compass rose
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-6]
realizes: [F-WOOD-6.UC-1]
satisfies: [F-WOOD-6.AC1, F-WOOD-6.AC2, F-WOOD-6.AC3]
screens: [SCR-WOOD-07]
source: [SRC-26#p15]
hash: 42d1352df181
pins: [definition@0.3.0, design@0.4.8]
---

G1: Set a shape of one wood into another.
P1: A closed shape lies on a face.
T1: The member selects the shape and clicks Inlay.
S1: On SCR-WOOD-07 the member sets the depth, the insert's stock and the fit.
S2: The member hovers the minimum inside radius and sees which bit sets it.
S3: The member clicks OK; the pocket and the insert appear.
X1: S1 — the shape is open → the gap is marked and OK is disabled
X2: S2 — a detail is finer than the bit → it is marked, and the member enlarges the shape or accepts the loss
O1: A pocket and a matching insert, both marked CNC.
<!-- file: prose.md -->
Both parts come from one shape, so moving or scaling the shape moves both.
