---
id: TC-1
title: A box from plain C
verifies: [C1, C4]
---

GoogleTest, linked with a test file compiled as C11.

**Given** only the public header.
**When** the C code creates a document, executes the commands for a 40 × 20 × 10 mm extrude, polls events, fetches the body's mesh, saves, and closes.
**Then** every call returns success; the mesh has 12 triangles, 6 distinct face IDs and 12 edge polylines with distinct IDs; and every normal has length 1 within 1e-6.
