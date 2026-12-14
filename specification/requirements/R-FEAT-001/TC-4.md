---
id: TC-4
title: Through the C interface
verifies: [C6]
---

GoogleTest, C interface contract test on the three systems.

**Given** an empty document.

**When** a command makes the 80 × 40 × 10 mm extrude, and the mesh is fetched.

**Then** the mesh has 12 triangles and 12 edge lines, and the public header compiles in a C file without any kernel header.
