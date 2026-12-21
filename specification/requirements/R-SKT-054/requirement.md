---
id: R-SKT-054
title: Axes stay visible while a sketch is open
status: active
version: 0.20.2
rev: 1
page: REQ.SKT
slot: reqs
order: 54
source: [F-SKT-1.C9, F-SKT-1.AC11]
constrained_by: [A-REND-1]
requires: [R-SKT-015]
design: [SCR-SKETCH-01.E3, SCR-SKETCH-01.E19, SCR-SKETCH-01.S10]
hash: be509674d4ab
refs: [A-REND-1, R-FEAT-005, R-SKT-048, R-VIEW-016, SCR-SKETCH-01]
pins: [specification@0.20.9]
---

C1: A-REND-1 MUST draw, while a sketch is open, the sketch's own x axis and y axis as lines through the sketch's origin and across the whole view, 1.5 px wide at 100 % interface scale and growing with it, at 70 % opacity, over the grid and the region fills and under every shape of the sketch.
C2: A-REND-1 MUST draw each X, Y and Z line of the project's origin that lies in the plane of the sketch, within 1e-6 mm, in the same way as C1, and draw none that crosses the plane, whose place is the origin mark.
C3: A-REND-1 MUST draw an axis that lies on a line of the project's origin in that line's colour, X red, Y green and Z blue, as R-VIEW-016 C2 and R-FEAT-005 C6 draw them, and any other x axis of a sketch red and y axis green, and draw a place where two lines lie on each other once.
C4: A-REND-1 MUST NOT draw an origin plane, the rectangle of a selected sketch or the ground grid while a sketch is open, so that the grey reference planes are the only part of the origin's drawing left out; while another face or plane is asked for the open sketch (SCR-SKETCH-01.S7) the origin planes MUST be there, as they can be clicked.
C5: A-REND-1 MUST keep the lines of C1 to C3 in the view while the bodies are hidden by R-SKT-048, while Project or From part shows them, and at 200 % interface scale.
V1: Sketches on the Top, Front and Right planes and on a face are opened with the bodies shown and hidden; the layers of the view are read for the lines, their colours, widths, opacity and order, and for the absence of any plane.
