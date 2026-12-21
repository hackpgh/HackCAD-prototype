---
id: R-SKT-055
title: Rulers along the edges of the sketch view
status: active
version: 0.20.0
rev: 0
page: REQ.SKT
slot: reqs
order: 55
source: [F-SKT-12.C1, F-SKT-12.C6, F-SKT-12.AC1, F-SKT-12.AC2]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-015, R-SKT-054]
design: [SCR-SKETCH-01.E17, SCR-SKETCH-01.S14, SCR-SKETCH-01.A5]
hash: 968c9fb2123e
---

C1: A-REND-1 MUST label, while a sketch is open, the vertical grid lines along the bottom edge of the sketch view with their coordinate along the sketch's x axis and the horizontal grid lines along the left edge with their coordinate along its y axis, each label centred on its line with a 5 px tick, in the project's units written as dimensions are, and measured from the sketch's origin (R-SKT-056, the plane's own 0,0 until one is set).
C2: A-REND-1 MUST label the line through the origin always and every n-th line from it, n being the smallest of 1, 2, 5, 10, 20, 50 and 100 steps of the grid that puts labelled lines at least 48 px apart on screen at 100 % interface scale (96 px at 200 %) and at least 12 px wider apart than the widest label along that edge, so that no two labels touch.
C3: A-REND-1 MUST change n only when the labelled lines would come within 48 px of each other, and go back to a smaller n when they are 56 px apart or more.
C4: A-REND-1 MUST write the labels in 11 px type at 100 % interface scale, growing with it, in the text colour of the look, with a minus sign for a negative value, keeping each label inside the view and outside the 18 px corner where the edges meet.
C5: A-REND-1 MUST name the sketch's axes at the far ends of the rulers, X at the right end of the bottom ruler and Y at the top of the left ruler on the Top plane, X and Z on the Front plane, Y and Z on the Right plane, and x and y on a face.
C6: A-REND-1 MUST redraw the labels within one frame of every zoom and pan, draw them over the grid and under the shapes, leave them out of picking, and keep them when the bodies are hidden.
C7: A-UI-1 MUST give the labels and ticks at least 4.5 to 1 contrast against the canvas in the light, dark and high contrast looks.
V1: A sketch is opened in millimetres, in decimal inches and in inch fractions on each plane and on a face, zoomed from 5 to 400 %, at 100 % and at 200 % interface scale, in each look; the labels, their boxes and their contrast are read from the layers.
<!-- file: TC-1.md -->
---
id: TC-1
title: Values and units on each plane
verifies: [C1, C5]
---

Framework: Qt Test.

**Given** an open sketch whose origin is the plane's 0,0, once in millimetres (grid step 10 mm), once in decimal inches (1 in) and once in inch fractions (1/2 in), on the Top, Front and Right planes and on a face.

**When** the labels are read.

**Then** the line through the origin reads 0, the line one step to the right of it reads that step in the project's units written as a dimension is, a line below it reads with a minus sign, the axes are named X and Y on the Top plane, X and Z on the Front plane, Y and Z on the Right plane and x and y on the face, and the left and bottom labels are on the lines of their own direction.
<!-- file: TC-2.md -->
---
id: TC-2
title: Spacing at every zoom
verifies: [C2, C3]
---

Framework: Qt Test.

**Given** a sketch in inch fractions, zoomed in steps from 5 % to 400 %.

**When** the labelled lines and the boxes of the labels are read at each zoom, then the zoom is moved in and out by 1 % steps across each point where n changes.

**Then** the labelled lines are at least 48 px apart (96 px at 200 % scale), at least 12 px wider than the widest label, the boxes of two labels never touch and none lies in the corner, the line through the origin is labelled at every zoom, and n does not change back until the lines are 56 px apart.
<!-- file: TC-3.md -->
---
id: TC-3
title: The looks, the scale and picking
verifies: [C4, C6, C7]
---

Framework: Qt Test.

**Given** an open sketch with its bodies shown and hidden, at 100 % and at 200 % interface scale, in the light, dark and high contrast looks.

**When** the view is panned and zoomed, a click is made on a label, and the contrast of the text against the canvas is read.

**Then** the type is 11 px (22 px at 200 %), the labels are redrawn within one frame, lie under the shapes and over the grid, take no click, stay while the bodies are hidden, and have a contrast of at least 4.5 to 1 in each look.
<!-- file: prose.md -->
**Requirement.** Along the bottom and left edges of an open sketch, small labels give the coordinate of the grid lines in the sketch's own axes, in the project's units, counted from the sketch's origin. They follow zoom and pan. They are spread so that they never touch: at most one label to 48 px of line, and wide labels such as 1 31/32 in are given more room. The line through the origin is always labelled, so zero is always found.

**Rationale.** A grid says how far apart things are but not what the lines are worth (SRC-43). The labels let a maker read a size or a place without dimensioning it, and are kept small and plain so that they do not take the view from the drawing.

**Verification.** The labels are read at many zooms, units, planes and looks.

- TC-1 (Qt Test): Values and units on each plane.
- TC-2 (Qt Test): Spacing at every zoom.
- TC-3 (Qt Test): The looks, the scale and picking.
