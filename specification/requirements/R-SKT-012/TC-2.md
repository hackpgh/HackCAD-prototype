---
id: TC-2
title: Tangent at the end
verifies: [C3]
---

Framework: GoogleTest.

**Given** a horizontal line that ends at (0,0), and a spline that starts there with a tangent rule.

**When** the spline's second point is moved to (10, 25).

**Then** the spline's direction at (0,0) is (1,0) within 1e-6 rad.
