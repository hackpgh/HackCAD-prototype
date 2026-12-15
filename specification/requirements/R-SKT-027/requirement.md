---
id: R-SKT-027
title: Projected geometry outlives its source
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 27
source: [F-SKT-6.C4]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-026]
design: [SCR-SKETCH-01.S6]
hash: 0583f088ceb6
pins: [specification@0.10.1]
---

C1: A-DOC-1 MUST keep projected geometry whose source edge can no longer be found, at its last position and with the status `source lost`.
C2: A-UI-1 MUST draw it in grey dashes with a broken-link mark, and show "1 projected edge lost its source", or the number of edges, in the hint bar when the sketch is open.
C3: A-UI-1 MUST offer Pick a new source and Break link on such an edge.
C4: A-DOC-1 MUST keep the constraints and dimensions on the edge after Pick a new source when the new edge is of the same kind, and after Break link in every case.
C5: A-DOC-1 MUST turn the edge into ordinary geometry on Break link, and lock it in place.
V1: The source is deleted, and each of the two repairs leaves the sketch `defined`.
