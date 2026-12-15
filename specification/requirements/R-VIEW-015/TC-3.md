---
id: TC-3
title: The row is small in a small window
verifies: [C11]
---

Qt Test, shell (`viewport_buttons_test`; the test is not written yet, see the issue filed in the audit #168).

**Given** a project with a box in a window of 1280 × 800 at 100 % scale, the view cube showing, then the axis widget.
**When** the bounds of the four buttons are read together with the size of the 3D view.
**Then** the row is at most 10 % of the width and 5 % of the height of the 3D view (102 × 24 px against about 1200 × 700 px), with the cube and with the axes.
