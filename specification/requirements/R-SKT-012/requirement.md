---
id: R-SKT-012
title: Splines and rounded sketch corners
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 12
source: [F-SKT-2.C1, F-SKT-2.C2]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-008, R-SKT-011]
design: [SCR-SKETCH-01.E1]
hash: 325ab035b7dd
pins: [specification@0.5.0]
---

C1: A-UI-1 MUST draw a spline through the clicked points and end it on a double-click or Enter.
C2: A-SOLV-1 MUST represent a spline as a curve with continuous curvature that passes through its points, and let each point take constraints and dimensions.
C3: A-SOLV-1 MUST keep a spline tangent to a line or arc at an end that has a tangent constraint.
C4: A-DOC-1 MUST let points be added to a spline and removed from it, down to two.
C5: A-DOC-1 MUST replace the corner where two lines or arcs meet with a tangent arc of the given radius, and dimension that radius.
C6: A-DOC-1 MUST keep the corner's original point as a construction point, so that dimensions to it still hold.
C7: A-UI-1 MUST show the largest radius that fits, and create nothing, when the given radius does not fit.
V1: A spline is sampled for its points and curvature, and a filleted corner for tangency and radius.
