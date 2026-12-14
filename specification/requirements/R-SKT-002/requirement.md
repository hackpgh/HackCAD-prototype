---
id: R-SKT-002
title: The solver reports what is still free
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 2
source: [F-SKT-3.C3, F-SKT-4.C1, F-SKT-4.C2]
constrained_by: [A-SOLV-1]
requires: [R-SKT-001]
hash: 5681f90efba1
---

C1: A-SOLV-1 MUST report the number of remaining degrees of freedom of a solved sketch, counting 2 for a free point, 4 for a line, 3 for a circle, 5 for an arc and 5 for an ellipse before constraints.
C2: A-SOLV-1 MUST report for each entity whether it is free or fully defined.
C3: A-SOLV-1 MUST report for a free entity the independent directions in which it can move, as unit vectors or rotations about a point.
C4: A-SOLV-1 MUST report the state of the sketch as `free`, `defined` or `conflict`.
C5: A-SOLV-1 MUST NOT count reference geometry or construction status as a freedom.
V1: The reported count matches the count worked out by hand for each fixture.
