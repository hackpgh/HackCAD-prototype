---
id: TC-1
title: From free to defined
verifies: [C1, C2, C3]
---

Framework: GoogleTest.

**Given** a rectangle with no sizes.

**When** the sentence is produced, and again after a width of 50, a height of 30, a horizontal distance to the origin, and a vertical one.

**Then** the sentences are "3 things free: width, height, position", "2 things free: height, position", "1 thing free: position", "1 thing free: vertical position" and "Fully defined".
