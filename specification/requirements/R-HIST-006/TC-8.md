---
id: TC-8
title: A face not found at opening stays where it was
verifies: [C11]
---

Framework: GoogleTest (repair.a_face_not_found_at_opening_is_to_check_and_no_change).

**Given** a sketch on a side face of extrude-1, and the same document with its face name changed to a name of another face of the block, and to a name of a block that does not exist.

**When** each document is opened.

**Then** the sketch is listed to check with "What it lies on cannot be found.", its plane is where it was within 1e-9 mm, the document is not unsaved, and there is no step of the history to undo.
