---
id: TC-2
title: A rectangle loses freedom step by step
verifies: [C1, C2, C4]
---

Framework: GoogleTest.

**Given** a rectangle made of four joined lines with two horizontal and two vertical rules.

**When** it is solved, then a width of 50 is added, then a height of 30, then a lock on its lower left corner, solving after each.

**Then** the counts are 4, 3, 2 and 0; the state is `free` three times and then `defined`, with all four lines reported as fully defined.
