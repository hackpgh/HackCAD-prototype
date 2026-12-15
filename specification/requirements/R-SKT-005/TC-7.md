---
id: TC-7
title: The axes of the origin planes
verifies: [C9]
---

Framework: GoogleTest.

**Given** an empty part.

**When** a sketch is attached to the Top, the Front and the Right plane.

**Then** the normals are (0,0,1), (0,-1,0) and (1,0,0), and the X axes are (1,0,0), (1,0,0) and (0,1,0).
