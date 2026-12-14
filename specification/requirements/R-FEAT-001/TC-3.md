---
id: TC-3
title: Mesh within tolerance
verifies: [C3, C4]
---

GoogleTest.

**Given** a Ø20 × 10 mm cylinder, chord tolerance 0.05 mm, angle 15°.

**When** it is meshed.

**Then** no triangle's centre is more than 0.05 mm from the cylinder, at least 24 facets go round it, every triangle has a face number from 1 to 3, and the mesh is closed.
