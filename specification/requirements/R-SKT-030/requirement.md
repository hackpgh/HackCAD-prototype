---
id: R-SKT-030
title: Distances to a slot go to its centre line
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 30
source: [F-SKT-8.C3, F-SKT-8.AC3]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-009, R-SKT-028]
design: [SCR-SKETCH-04.I3]
hash: 87bf82d71b38
pins: [specification@0.10.28]
---

C1: A-SOLV-1 MUST measure a distance between a slot and another item from the slot's centre line, when the slot is picked as a shape.
C2: A-SOLV-1 MUST treat a rectangle that reaches from one edge of its face to the opposite edge as a slot, with its centre line along its length.
C3: A-SOLV-1 MUST measure from a slot's edge when the pick is within 4 screen pixels of that edge and Ctrl is held, or when the edge has been selected before the tool starts.
C4: A-UI-1 MUST show the centre line as a dashed line while a distance to it is being placed.
C5: A-UI-1 MUST show, while a slot is being drawn, its width field first and then its distance from the nearest parallel edge to the centre line.
V1: The T-track slot of SRC-20 is dimensioned with two typed values, and its edges are where the arithmetic puts them.
