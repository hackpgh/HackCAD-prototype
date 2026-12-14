---
id: TC-2
title: Curves
verifies: [C4, C7]
---

GoogleTest, core.

**Given** a sketch with one spline, one ellipse, a construction circle and a reference overlay.
**When** it is exported in the 2000 form, with "polylines", and in R12.
**Then** the first has one SPLINE and one ELLIPSE; the others have only polylines that deviate by at most 0.01 mm; and none contains the construction circle or the reference.
