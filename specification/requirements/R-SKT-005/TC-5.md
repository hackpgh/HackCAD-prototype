---
id: TC-5
title: Datum and origin planes
verifies: [C1]
---

Framework: GoogleTest.

**Given** an empty part and a datum plane 25 mm above the Top plane.

**When** one sketch is attached to the Right plane and one to the datum plane.

**Then** their normals are (1,0,0) and (0,0,1), and the second lies at z = 25.
