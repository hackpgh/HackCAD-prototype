---
id: TC-1
title: Values and units on each plane
verifies: [C1, C5]
---

Framework: Qt Test.

**Given** an open sketch whose origin is the plane's 0,0, once in millimetres (grid step 10 mm), once in decimal inches (1 in) and once in inch fractions (1/2 in), on the Top, Front and Right planes and on a face.

**When** the labels are read.

**Then** the line through the origin reads 0, the first labelled line to the right of it, two or five steps away, reads that distance in the project's units written as a dimension is but without the unit, the lines below and to the left of it read with a minus sign, the axes are named X and Y on the Top plane, X and Z on the Front plane, Y and Z on the Right plane and x and y on the face, and the left and bottom labels are on the lines of their own direction.
