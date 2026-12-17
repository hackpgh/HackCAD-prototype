---
id: R-SKT-001
title: Sketch entities and geometric rules are solved
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 1
source: [F-SKT-3.C1, F-SKT-2.AC1]
constrained_by: [A-SOLV-1]
hash: 69eb9e5e495b
pins: [specification@0.10.15]
---

C1: A-SOLV-1 MUST represent points, lines, circular arcs, circles and ellipses as sketch entities with permanent IDs that do not change when the sketch is solved, saved or reopened.
C2: A-SOLV-1 MUST solve these constraint types: coincident, horizontal, vertical, parallel, perpendicular, tangent, equal, symmetric, midpoint, concentric, collinear, on curve and lock.
C3: A-SOLV-1 MUST return a solution in which every driving constraint is met within 1e-6 mm for lengths and 1e-6 rad for angles.
C4: A-SOLV-1 MUST leave the sketch's geometry unchanged and return the status `failed` when it finds no solution within 100 iterations.
C5: A-SOLV-1 MUST return bit-identical results for the same input on the same platform.
C6: A-SOLV-1 MUST reject a constraint whose entity types it does not accept, with an error that names the constraint type and the entity types, before solving.
C7: A-SOLV-1 MUST solve these numeric constraints: length, horizontal distance, vertical distance, shortest distance, radius, diameter and angle.
V1: After solving, each rule is measured on the returned geometry and lies within tolerance; a failed or rejected solve returns the input geometry.
