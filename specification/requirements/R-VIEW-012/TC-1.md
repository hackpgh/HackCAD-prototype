---
id: TC-1
title: One pick, two picks, next measurement
verifies: [C1, C2, C3, C6]
---

Qt Test, shell.

**Given** a 40 × 20 × 10 mm box with an 8 mm hole, in a project in mm.
**When** Shift+M is pressed, the hole's edge is clicked, then two opposite corners of the box, one after the other, following a "Clear".
**Then** the panel first shows "Diameter 8 mm" and radius 4 mm; then "Distance 45.83 mm" with 40, 20 and 10 mm along X, Y and Z, and a grey line with a label between the corners. A further click on an edge shows only that edge's length. Each of the other three ways to start opens the same panel.

Test: `viewport_measure_test` `aHoleAndTwoCorners` and `everyWayInOpensIt`.
