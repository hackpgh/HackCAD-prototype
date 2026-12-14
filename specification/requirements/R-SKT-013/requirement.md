---
id: R-SKT-013
title: Offset, trim and extend
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 13
source: [F-SKT-2.C2, F-SKT-2.AC5]
constrained_by: [A-DOC-1, A-KERN-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-008, R-SKT-011]
design: [SCR-SKETCH-01.E1, SCR-SKETCH-01.I3, SCR-SKETCH-01.I8]
hash: 89a5131ad441
pins: [specification@0.5.0]
---

C1: A-SOLV-1 MUST create curves parallel to a selected chain at a typed distance, outward when the distance is positive and inward when it is negative.
C2: A-SOLV-1 MUST keep an offset chain at its distance from its original when either changes, and show the distance as one Offset dimension.
C3: A-SOLV-1 MUST accept projected geometry as the original of an offset.
C4: A-KERN-1 MUST drop an offset segment that shrinks to nothing, and refuse an inward offset that leaves no outline, naming the largest distance that works.
C5: A-UI-1 MUST remove the piece of a curve under the pointer, up to the nearest crossing on each side, while T is held and the mouse drags, or while the Trim tool is active.
C6: A-UI-1 MUST extend a curve to the next curve it would meet when Shift is held during Trim.
C7: A-DOC-1 MUST keep the constraints of a trimmed curve that can still hold, remove the others, and report how many were removed in the hint bar.
V1: Offsets are compared with exact parallel outlines, and trimmed sketches with the expected entities and rules.
