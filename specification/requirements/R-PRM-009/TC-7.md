---
id: TC-7
title: A part is deleted
verifies: [C12]
---

Framework: GoogleTest.

**Given** the part Back with rib_t and the setting length, and half = Back.length / 2 in the project.

**When** Back is deleted; half becomes 25 mm, and Back is deleted again; then one undo.

**Then** the first is refused and names half; the second removes both parameters of Back; the undo brings them back with the part.
