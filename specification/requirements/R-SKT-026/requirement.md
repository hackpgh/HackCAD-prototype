---
id: R-SKT-026
title: Project edges and faces into a sketch, linked
status: active
version: pending
rev: 3
page: REQ.SKT
slot: reqs
order: 26
source: [F-SKT-6.C1, F-SKT-6.C2, F-SKT-6.AC1, F-SKT-6.AC2, F-SKT-6.AC4]
constrained_by: [A-DOC-1, A-EVAL-1, A-KERN-1, A-NAME-1, A-SOLV-1]
requires: [R-SKT-002, R-SKT-005]
design: [SCR-SKETCH-01.E9]
hash: b3a1c5f38f0a
pins: [specification@0.21.4]
refs: [A-DOC-1, A-EVAL-1, A-KERN-1, A-NAME-1, A-SOLV-1]
---

C1: A-KERN-1 MUST project a picked edge, or every edge of a picked face, at right angles onto the sketch plane, from any body in the project.
C2: A-KERN-1 MUST keep the kind of curve where the projection allows it: a line gives a line, a circle parallel to the plane gives a circle, a tilted circle gives an ellipse, an edge seen from its end gives a point, and any other curve gives a spline through 17 points of it.
C3: A-NAME-1 MUST link each projected entity to its source edge with a persistent reference.
C4: A-EVAL-1 MUST recompute projected geometry on every rebuild in which its source changed, before the sketch is solved.
C5: A-SOLV-1 MUST treat projected geometry as fixed, and accept it in constraints and dimensions.
C6: A-DOC-1 MUST let projected geometry bound regions like drawn geometry, unless it is switched to construction.
C7: A-DOC-1 MUST NOT project the same edge into a sketch twice.
C8: A-EVAL-1 MUST refuse to project an edge that depends on the sketch itself, with the reason "This edge is built from this sketch".
C9: A-DOC-1 MUST leave out of a picked face the edges that fall on geometry that is projected already.
C10: A-EVAL-1 MUST look for a source edge in the body as it stood before the sketch, and in the present body only for an edge that a later step made.
V1: Projected coordinates equal the exact projection before and after the source changes.
