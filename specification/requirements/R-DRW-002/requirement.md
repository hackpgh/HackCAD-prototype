---
id: R-DRW-002
title: Projected views with hidden lines
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 2
source: [F-DRW-1.C1, F-DRW-1.AC3]
constrained_by: [A-DRW-1, A-KERN-1, M-DRW-1]
design: [SCR-DRAW-01.E1, SCR-DRAW-01.E7, SCR-DRAW-01.I3, SCR-DRAW-01.A2]
requires: [R-DRW-001]
hash: 6cb6e028e2cc
pins: [specification@0.20.18]
---

C1: A-KERN-1 MUST compute the visible and hidden edges of a body or assembly for a viewing direction, with arcs and circles returned as true arcs.
C2: A-DRW-1 MUST draw visible edges solid, 0.5 mm wide, and hidden edges dashed, 0.25 mm wide, with a dash of 3 mm and a gap of 1.5 mm on paper at every scale.
C3: A-DRW-1 MUST hide edges between tangent faces in the projected views, and hidden edges in isometric views, unless turned on for the view.
C4: A-DRW-1 MUST draw centre marks on circles and centre lines on cylinders seen from the side.
C5: A-DRW-1 MUST leave out bodies with the process ref, unless the view is set to show them.
C6: A-DRW-1 MUST keep a projected view aligned with its parent when it is dragged, unless the member frees it.
C7: A-DRW-1 MUST cache each view's lines by the input hash of its bodies and compute only the views whose hash changed.
V1: Known solids give the expected number and kind of visible and hidden lines at true size.
