---
id: R-SKT-002
title: The solver reports what is still free
status: active
version: 0.8.0
rev: 1
page: REQ.SKT
slot: reqs
order: 2
source: [F-SKT-3.C3, F-SKT-4.C1, F-SKT-4.C2]
constrained_by: [A-SOLV-1]
requires: [R-SKT-001]
hash: 00b94b7f5a20
refs: [A-SOLV-1]
pins: [specification@0.10.15]
---

C1: A-SOLV-1 MUST report the number of remaining degrees of freedom of a solved sketch, counting 2 for a free point, 4 for a line, 3 for a circle, 5 for an arc and 5 for an ellipse before constraints.
C2: A-SOLV-1 MUST report for each entity whether it is free or fully defined.
C3: A-SOLV-1 MUST report for a free entity the independent directions in which it can move, as unit vectors, rotations about a point, or a change of size.
C4: A-SOLV-1 MUST report the state of the sketch as `free`, `defined` or `conflict`.
C5: A-SOLV-1 MUST NOT count reference geometry or construction status as a freedom.
V1: The reported count matches the count worked out by hand for each fixture.
