---
id: TC-1
title: The Gridfinity set
verifies: [C1, C2, C6]
---

Framework: GoogleTest.

**Given** project A with the group Gridfinity (grid = 42, height_unit = 7), and an empty project B.

**When** the set is copied from A and pasted in B; then grid becomes 50 in A.

**Then** B has the group Gridfinity with 42 and 7, also after the change; one undo in B removes both.
