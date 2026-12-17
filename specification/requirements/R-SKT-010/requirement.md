---
id: R-SKT-010
title: Obvious rules are added while drawing
status: active
version: 0.8.12
rev: 1
page: REQ.SKT
slot: reqs
order: 10
source: [F-SKT-3.C2, F-SKT-3.AC1]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-008]
design: [SCR-SKETCH-01.E5, SCR-SKETCH-01.I5, UXR-SKETCH-003.C1]
hash: 129aea5f85f1
refs: [A-SOLV-1, A-UI-1]
pins: [specification@0.10.15]
---

C1: A-SOLV-1 MUST propose a horizontal or vertical constraint for a new line within 3° of that direction.
C2: A-SOLV-1 MUST propose a coincident, midpoint or on curve constraint for a new point within 8 screen pixels of an existing point, the middle of a line, or a curve, in that order of preference.
C3: A-SOLV-1 MUST propose a tangent constraint for an arc drawn from the end of a line or arc and starting within 3° of its direction.
C4: A-SOLV-1 MUST propose a parallel or perpendicular constraint for a new line that meets an existing line within 3° of 0° or 90°, only when C1 proposes nothing.
C5: A-UI-1 MUST show the glyph of each proposed constraint while the shape is being drawn, and add the constraint when the shape is finished.
C6: A-UI-1 MUST add no automatic constraint to a shape drawn while Alt is held, except the joins inside the shape itself and between the lines of a chain.
C7: A-SOLV-1 MUST NOT propose a constraint that is implied by, or clashes with, those already there.
C8: A-SOLV-1 MUST propose to lock a new point at the origin when it is within 8 screen pixels of it and of no other point.
C9: A-SOLV-1 MUST propose an on curve constraint for a new circle or three-point arc drawn through an existing point.
C10: A-SOLV-1 MAY move existing geometry to add a proposed constraint only when the constraint cannot be met otherwise, and by no more than twice the sum of the distances that C1 and C2 allow.
C11: A-UI-1 MUST make the 8 screen pixels grow with the interface scale.
C12: A-SOLV-1 MUST keep the end of a shape with a typed size where that size puts it, also when a point is near the pointer.
V1: Lines at 2.9° and 3.1° are drawn, with and without Alt, and the rules that were added are compared.
