---
id: TC-8
title: A spline that meets a line becomes tangent by itself
verifies: [C8]
---

Framework: GoogleTest (`sketch_spline` or `sketch_suggest`; the test is not written yet, see the issue filed in the audit #168).

**Given** a line ending at (0,0) along the X axis.

**When** a spline is drawn that starts at (0,0) and whose second point is placed so that its start direction is 2° off the line's, and again with 5° off.

**Then** with 2° off the sketch holds a tangent rule between the line and the spline, and with 5° off it holds none.
