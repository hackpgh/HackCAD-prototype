---
id: TC-4
title: What counts as a step's area
verifies: [C2, C3]
---

Framework: Qt Test.

**Given** the part of TC-1 with, in addition, a fifth step, a fillet that failed, and a Sketch 3 with no curves.

**When** each of these is chosen in turn and the area of interest is read: Sketch 2; Extrude 2; Extrude 1 and Extrude 2 together (Shift+click); the failed fillet; Sketch 3; the part's row in the model tree; Roll to end.

**Then** the areas are: the points of Sketch 2's curves; the points of the faces Extrude 2 changed, which lie on Extrude 1's body as it has no body of its own; the union of the faces of both; the bounding box of the part's bodies as shown, for the failed fillet and for Sketch 3; the box of the part's bodies as shown for the part's row; the box of the finished part after Roll to end.

Test: `viewport_step_framing_test` `areaOfEachKindOfStep`.
