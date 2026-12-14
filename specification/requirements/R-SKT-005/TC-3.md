---
id: TC-3
title: A sketch on another part's face
verifies: [C1, C7]
---

Framework: GoogleTest.

**Given** a part "End plate", active and empty, and a part "Rail" with one extruded body.

**When** a sketch is attached to the rail's end face.

**Then** the sketch is listed in End plate, its plane lies on the rail's end face, and Rail's feature list is unchanged.
