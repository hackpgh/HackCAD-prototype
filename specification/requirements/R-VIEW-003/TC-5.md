---
id: TC-5
title: Exactly between two triangles
verifies: [C9]
---

Framework: GoogleTest and Qt Test.

**Given** a 40 mm box seen straight from the front, the top and the right without perspective, and in the isometric view with it.

**When** the pointer is put exactly on the diagonal of the face, at its middle and at ten more points, and on a corner where triangles of a face with a hole meet, with a click at each.

**Then** every point lights up and selects that face, and none selects the body behind it or nothing.
