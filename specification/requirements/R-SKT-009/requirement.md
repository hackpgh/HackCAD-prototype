---
id: R-SKT-009
title: Draw slots, polygons and ellipses
status: active
version: 0.8.12
rev: 1
page: REQ.SKT
slot: reqs
order: 9
source: [F-SKT-2.C1, F-SKT-2.AC2, F-SKT-2.AC3]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-008]
design: [SCR-SKETCH-01.E1, SCR-SKETCH-01.E11]
hash: 4446990ca75d
pins: [specification@0.10.28]
refs: [A-DOC-1, A-UI-1]
---

C1: A-UI-1 MUST draw a slot from its two centres and then its width.
C2: A-DOC-1 MUST create a slot as two parallel lines and two tangent arcs with a construction centre line, and dimension its overall length and its width.
C3: A-UI-1 MUST draw a regular polygon from its centre and a corner, with 3 to 64 sides, starting at 6.
C4: A-DOC-1 MUST keep a polygon's sides equal and its corners on one construction circle.
C5: A-UI-1 MUST draw an ellipse from its centre, the end of its long axis and the end of its short axis, and accept a typed full length for each axis.
C6: A-UI-1 MUST show the reason beside the value and draw nothing when the number of sides is outside 3 to 64, or a slot's length is less than its width.
C7: A-DOC-1 MUST keep an ellipse whose second axis was drawn or typed longer than its first, with the longer one as its long axis.
V1: Each tool's result is compared with its exact outline and its area.
