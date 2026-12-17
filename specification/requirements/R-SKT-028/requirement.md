---
id: R-SKT-028
title: One Dimension tool picks the kind from the clicks
status: active
version: 0.10.15
rev: 1
page: REQ.SKT
slot: reqs
order: 28
source: [F-SKT-8.C1, F-SKT-8.AC8]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-019, R-PRM-006]
design: [SCR-SKETCH-04.E1, SCR-SKETCH-04.E3, SCR-SKETCH-04.S5, SCR-SKETCH-04.I1, SCR-SKETCH-04.I2]
hash: f0cd6bdbc369
pins: [specification@0.10.28]
refs: [A-SOLV-1, A-UI-1]
---

C1: A-SOLV-1 MUST choose the dimension from the picked items and the mouse position: a line gives its length, or its horizontal or vertical extent when the mouse is above or below, or left or right, of its bounding box; 2 points give their horizontal, vertical or direct distance by the same rule.
C2: A-SOLV-1 MUST give the shortest distance for a point and a line or for 2 parallel lines, the diameter for a circle, the radius for an arc, and the angle for 2 lines that are not parallel.
C3: A-UI-1 MUST give the angle to the horizontal when A is pressed after one line, and the arc length when L is pressed after an arc.
C4: A-UI-1 MUST switch between radius and diameter on a right-click while placing, and on the label's menu later.
C5: A-UI-1 MUST show the dimension that a click would place, with its present value, as a ghost.
C6: A-UI-1 MUST open the value field on the placed dimension, and make it driving with the typed value on Enter, or with its present value when nothing is typed.
C7: A-UI-1 MUST say in the hint bar what to pick when the items have no dimension in common, and place nothing.
C8: A-SOLV-1 MUST refuse a length, distance, diameter or radius that is zero or negative, with "This size must be more than 0".
C9: A-UI-1 MUST accept in the value field of a size a number with a unit, a parameter name and a formula such as "=width/2", and open the same field on a double-click of the label of a placed size.
V1: Each pick in the reference guide's table gives its dimension with the right value.
