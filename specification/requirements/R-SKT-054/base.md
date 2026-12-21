---
id: R-SKT-054
title: Axes stay visible while a sketch is open
status: active
version: 0.20.0
rev: 0
page: REQ.SKT
slot: reqs
order: 54
source: [F-SKT-1.C9, F-SKT-1.AC11]
constrained_by: [A-REND-1]
requires: [R-SKT-015]
design: [SCR-SKETCH-01.E3, SCR-SKETCH-01.E19, SCR-SKETCH-01.S10]
hash: 2181901e0fb9
---

C1: A-REND-1 MUST draw, while a sketch is open, the sketch's own x axis and y axis as lines through the sketch's origin and across the whole view, 1.5 px wide at 100 % interface scale and growing with it, at 70 % opacity, over the grid and the region fills and under every shape of the sketch.
C2: A-REND-1 MUST draw each X, Y and Z line of the project's origin that lies in the plane of the sketch, within 1e-6 mm, in the same way as C1, and draw none that crosses the plane, whose place is the origin mark.
C3: A-REND-1 MUST draw an axis that lies on a line of the project's origin in that line's colour, X red, Y green and Z blue, as R-VIEW-016 C2 and R-FEAT-005 C6 draw them, and any other x axis of a sketch red and y axis green, and draw a place where two lines lie on each other once.
C4: A-REND-1 MUST NOT draw an origin plane, the rectangle of a selected sketch or the ground grid while a sketch is open, so that the grey reference planes are the only part of the origin's drawing left out.
C5: A-REND-1 MUST keep the lines of C1 to C3 in the view while the bodies are hidden by R-SKT-048, while Project or From part shows them, and at 200 % interface scale.
V1: Sketches on the Top, Front and Right planes and on a face are opened with the bodies shown and hidden; the layers of the view are read for the lines, their colours, widths, opacity and order, and for the absence of any plane.
<!-- file: TC-1.md -->
---
id: TC-1
title: The Top, Front and Right planes
verifies: [C1, C2, C3]
---

Framework: Qt Test.

**Given** Sketch 1 open on the Top plane, then Sketch 2 on the Front plane and Sketch 3 on the Right plane, each with a 100 × 60 mm rectangle, at 100 % interface scale.

**When** the layers of the view are read for each.

**Then** on the Top plane the lines are red along x and green along y; on the Front plane red along x and blue along y (the Z line); on the Right plane green along x (the Y line) and blue along y; each is 1.5 px wide at 70 % opacity, spans the view, lies over the grid and the region fill and under the rectangle's curves, and no line is drawn twice where two coincide.
<!-- file: TC-2.md -->
---
id: TC-2
title: A sketch on a face
verifies: [C1, C2, C3]
---

Framework: Qt Test.

**Given** a sketch open on the top face of a box 20 mm above the Top plane.

**When** the layers are read.

**Then** the sketch's x is red and its y green through the face's centroid, and no line of the project's origin is drawn, as none lies in the plane.
<!-- file: TC-3.md -->
---
id: TC-3
title: No plane, bodies shown and hidden, 200 %
verifies: [C4, C5]
---

Framework: Qt Test.

**Given** a sketch open on the Front plane in a project whose ground grid is on, at 100 % and at 200 % interface scale.

**When** the bodies are hidden with the switch of R-SKT-048, and shown again, and Project is started.

**Then** the lines of C1 to C3 are in the view in every case at 1.5 px (3 px at 200 %), and no layer is an origin plane, a selected sketch's rectangle or the ground grid.
<!-- file: prose.md -->
**Requirement.** While a sketch is open the axes stay in the view. The sketch's own x and y run through its origin across the whole view; where the X, Y or Z line of the project's origin lies in the sketch's plane it is drawn too, in its own colour: X red, Y green, Z blue. On the Top plane the sketch's axes are the X and Y lines, on the Front plane X and Z, on the Right plane Y and Z. A line that crosses the plane is only the origin mark. The grey reference planes, the rectangle of a selected sketch and the ground grid stay out of an open sketch.

**Rationale.** An earlier request hid the grey reference planes while sketching (SRC-43); the axes went with them, because only the ground grid of R-VIEW-016, which is for the 3D view without a sketch, drew the X and Y lines, and the sketch drew nothing but a small cross. The axes are what tells a maker where zero is, so they stay.

**Verification.** The layers of the view are read on each plane and on a face, with the bodies shown and hidden.

- TC-1 (Qt Test): The Top, Front and Right planes.
- TC-2 (Qt Test): A sketch on a face.
- TC-3 (Qt Test): No plane, bodies shown and hidden, 200 %.
