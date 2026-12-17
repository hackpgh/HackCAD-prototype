---
id: R-SKT-032
title: Dimensions are laid out like a technical drawing
status: active
version: 0.10.34
rev: 1
page: REQ.SKT
slot: reqs
order: 32
source: [F-SKT-8.C4, F-SKT-8.AC5]
constrained_by: [A-DOC-1, A-REND-1]
requires: [R-SKT-028]
design: [SCR-SKETCH-04.E4]
hash: de55f7e3b321
pins: [specification@0.10.27]
refs: [A-DOC-1, A-REND-1]
---

C1: A-REND-1 MUST place linear dimensions outside the shape's outline, with extension lines that start 3 px clear of the geometry and end 6 px past the dimension line.
C2: A-REND-1 MUST draw an arrow at each end of a dimension line, and move the arrows outside, pointing in, when the space between the extension lines is less than 40 px.
C3: A-REND-1 MUST stack parallel dimensions on one side outwards in tiers, the shortest nearest to the shape, with the first tier 28 px out and the next ones 22 px apart.
C4: A-REND-1 MUST write all text horizontally, breaking the dimension line, or beside the line for a vertical dimension, 4 px clear of it.
C5: A-REND-1 MUST draw a radius with a centre mark, thin dashed axis lines to the arc's tangent points, and a leader from the centre through the arc to a label outside.
C6: A-REND-1 MUST draw a diameter as a leader through the centre to a label outside, and an angle as an arc with an arrow at each end and its label in the angle, clear of the lines.
C7: A-REND-1 MUST NOT let a label cover the shape's outline or another label.
C8: A-REND-1 MUST dimension a group of equal features once.
C9: A-REND-1 MUST draw dimension lines 1 px wide in the colour of the sketch's defined lines at 70 % opacity, thinner than the sketch's own lines, and 12 px text on a white halo in the Standard style.
C10: A-DOC-1 MUST keep a label where the member has dragged it, relative to its dimension.
V1: A layout of twenty dimensions is checked for overlaps, tier distances and the position of every extension line.
