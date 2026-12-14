---
id: TC-1
title: Origin and axes on a box face
verifies: [C1, C3, C4, C6]
---

Framework: GoogleTest.

**Given** a box from (0,0,0) to (508, 355.6, 19) mm.

**When** a sketch is attached to its top face.

**Then** the origin is (254, 177.8, 19), the normal (0,0,1) and the X axis (1,0,0).
