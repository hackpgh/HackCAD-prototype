---
id: TC-1
title: A point on a line slides along it
verifies: [C1]
---

Framework: GoogleTest.

**Given** a line locked from (0,0) to (100,0) and a point on it at (20,0).

**When** the point is dragged to (60,25).

**Then** it ends at (60,0) within 1e-6 mm.
