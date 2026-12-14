---
id: TC-4
title: Mistakes
verifies: [C7, C8]
---

Framework: GoogleTest.

**Given** wall = 2.

**When** wall is set to "2 * * 3", and then to "4 / 0".

**Then** the first is refused at character 5 and the second with "This divides by zero"; wall is 2 throughout.
