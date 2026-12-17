---
id: R-SKT-007
title: Unsuitable faces lead to an offer, not a refusal
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 7
source: [F-SKT-1.C5, F-SKT-1.C6, F-SKT-1.AC5, F-SKT-1.AC6]
constrained_by: [A-DOC-1, A-KERN-1, A-UI-1]
requires: [R-SKT-005]
design: [DLG-SKETCH-01, FL-SKETCH-01]
hash: d0ffa2fdba18
pins: [specification@0.10.28]
---

C1: A-KERN-1 MUST classify a picked face as `narrow` when the shorter side of its bounding rectangle is under 3 mm, or, on a body made in the project, under one eighth of the longer side.
C2: A-UI-1 MUST classify a picked face as `turned away` when its normal is more than 80° from the direction to the viewer.
C3: A-UI-1 MUST offer, for a narrow or turned-away face, the Top, Front and Right planes moved through the picked point, and Use this face anyway.
C4: A-UI-1 MUST list first the plane whose normal is closest to the direction to the viewer.
C5: A-KERN-1 MUST compute, for a curved face, the plane tangent to the face at the picked point, with its origin at that point.
C6: A-UI-1 MUST offer, for a curved face, Tangent plane here and Projected sketch.
C7: A-DOC-1 MUST create no sketch when the offer is closed without a choice.
C8: A-DOC-1 MUST store on a projected sketch the curved face that its shapes are to be projected onto.
V1: The offer appears for each unsuitable fixture face and for none of the suitable ones.
