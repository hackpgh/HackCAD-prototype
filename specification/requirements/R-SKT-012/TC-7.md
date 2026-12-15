---
id: TC-7
title: A closed spline
verifies: [C1]
---

Framework: Qt Test, `viewport_edit_test aClosedSpline`.

**Given** the Spline tool and four clicks.

**When** the first point is clicked again.

**Then** the spline is closed and its area is shaded.
