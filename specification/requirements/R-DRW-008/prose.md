**Requirement.** The hole table lists every hole that opens towards the chosen view: its tag, X and Y, size and depth. Holes of the same size and type share a letter and are numbered, A1, A2, B1, from the smallest size up, then left to right and bottom to top. X and Y are measured from the lower left corner of the part, or another point the member picks; that point is marked 0,0. A hole right through says THRU; a blind tapped hole gives the depth of its thread. Tags stand beside their holes. When a hole moves or changes, its row follows; unchanged holes keep their tags, so notes made in the shop stay valid, and the tag of a hole that is gone is not used again. A view without holes gets a message. Each flat view can have one table; sections, details and isometric views have none.

**Rationale.** MC-3 asks for an automatic hole table (SRC-15#p20). Tag order and columns are assumed.

**Verification.** GoogleTest on a plate with known holes.
