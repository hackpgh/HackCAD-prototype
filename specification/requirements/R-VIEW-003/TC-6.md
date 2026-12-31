---
id: TC-6
title: The middle of a narrow face
verifies: [C1]
---

Framework: GoogleTest, `scene.the_middle_of_a_narrow_face_is_the_face`.

**Given** a plate seen from the side, so that its edge face is 4, 6, 9, 11 and 15 px high.

**When** the pointer is in the middle of that face, on its edge, and beside it.

**Then** the middle gives the face, the edge and the place beside it give the edge.
