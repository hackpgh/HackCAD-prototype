---
id: R-LIB-018
title: The shape of a library part, seen from a side
status: draft
version: pending
rev: 0
page: REQ.LIB
slot: reqs
order: 18
hash: 3be63c87a01d
source: [F-SKT-13.C1, F-SKT-13.C2, F-SKT-13.C4, F-SKT-13.C6, F-SKT-13.AC1, F-SKT-13.AC2, F-SKT-13.AC4, SRC-44]
constrained_by: [A-KERN-1, A-LIB-1, A-SOLV-1, M-LIB-1, M-SKT-1]
requires: [R-LIB-001, R-SKT-026, R-SKT-052]
design: [SCR-LIB-01.E9, SCR-LIB-01.S6]
---

C1: A-KERN-1 MUST give the shape of a library part, built at a chosen size and with chosen settings, as seen square from the top, the front and the side of the part's own frame (against its z axis, along its y axis and against its x axis).
C2: A-KERN-1 MUST give as the shape the outer outline of the part, and on request also the edges inside it that are seen from that side, without the hidden ones and without any line twice.
C3: A-KERN-1 MUST keep the kind of curve as R-SKT-026.C2 says, and join pieces that lie on one line or one circle into one.
C4: A-LIB-1 MUST bring a closed chain of a sketch of the part that gives the outline, or a part of it, in with the entities, the rules and the sizes it has there, a polygon as a polygon of R-SKT-052, at the values of the chosen size.
C5: A-SOLV-1 MUST give the lines, arcs and circles that C4 does not cover rules and sizes of their own: ends that meet, tangents, horizontal, vertical, equal and concentric where they hold, and sizes for the rest.
C6: A-SOLV-1 MUST leave a shape with exactly three free motions, its place in two directions and its angle, and no rule that repeats another, whichever of C4 and C5 made it.
C7: A-LIB-1 MUST hold a shape with splines or ellipses together as one, so that C6 holds for it too, and say that it did.
C8: A-LIB-1 MUST place the shape with the axis or the middle of the part at 0,0, as a point of the shape that rules can use.
C9: A-LIB-1 MUST give a reason in place of a shape for a side from which the part has no closed outline.
V1: The shape of every built-in part is made from the three sides at its smallest and largest size, and its extent is compared with that of the body.
