---
id: TC-2
title: A missing name
verifies: [C3]
---

Framework: GoogleTest.

**Given** a set with inner = grid - 2 * wall, where wall = 1.2 is not in the set.

**When** it is pasted in an empty project.

**Then** the list names wall as added with the value 1.2, and inner is 39.6.
