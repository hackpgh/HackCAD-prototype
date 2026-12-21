---
id: R-SKT-055
title: Rulers along the edges of the sketch view
status: active
version: 0.20.3
rev: 1
page: REQ.SKT
slot: reqs
order: 55
source: [F-SKT-12.C1, F-SKT-12.C6, F-SKT-12.AC1, F-SKT-12.AC2]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-015, R-SKT-054]
design: [SCR-SKETCH-01.E17, SCR-SKETCH-01.S14, SCR-SKETCH-01.A5]
hash: 55814423e95d
refs: [A-REND-1, A-UI-1, R-SKT-056]
pins: [specification@0.20.9]
---

C1: A-REND-1 MUST label, while a sketch is open, the vertical grid lines along the bottom edge of the sketch view with their coordinate along the sketch's x axis and the horizontal grid lines along the left edge with their coordinate along its y axis, each label centred on its line with a 5 px tick, in the project's units written as dimensions are but without the unit, and measured from the sketch's origin (R-SKT-056, the plane's own 0,0 until one is set); each edge takes the axis whose lines stand on it, so a view turned by a quarter or from the other side is labelled too, and while the view does not look straight at the plane there are no rulers.
C2: A-REND-1 MUST label the line through the origin always and every n-th line from it, n being the smallest of 1, 2, 5, 10, 20, 50 and 100 steps of the grid that puts labelled lines at least 48 px apart on screen at 100 % interface scale (96 px at 200 %) and at least 12 px wider apart than the widest label along that edge, so that no two labels touch; an n whose labels the units cannot write exactly is passed over, a line too near the end of an edge for its label has neither label nor tick, and the label of the origin moves in from the end instead.
C3: A-REND-1 MUST change n only when the labelled lines would come within 48 px of each other, and go back to a smaller n when they are 56 px apart or more and at least 20 px wider apart than the widest label; when the step of the grid itself changes, n is chosen anew.
C4: A-REND-1 MUST write the labels in 11 px type at 100 % interface scale, growing with it, in the text colour of the look on a plate of the canvas colour, 90 % opaque, with a minus sign for a negative value, keeping each label inside the view and outside the 18 px corner where the edges meet.
C5: A-REND-1 MUST name the sketch's axes at the far ends of the rulers, X at the right end of the bottom ruler and Y at the top of the left ruler on the Top plane, X and Z on the Front plane, Y and Z on the Right plane, and x and y on a face; the names are bold and in the text colour, and a capital is used only for an axis that is the project's own line through its origin.
C6: A-REND-1 MUST redraw the labels within one frame of every zoom and pan, draw them over the grid and under the shapes, leave them out of picking, and keep them when the bodies are hidden.
C7: A-UI-1 MUST give the labels and ticks at least 4.5 to 1 contrast against the canvas in the light, dark and high contrast looks.
V1: A sketch is opened in millimetres, in decimal inches and in inch fractions on each plane and on a face, zoomed from 5 to 400 %, at 100 % and at 200 % interface scale, in each look; the labels, their boxes and their contrast are read from the layers.
