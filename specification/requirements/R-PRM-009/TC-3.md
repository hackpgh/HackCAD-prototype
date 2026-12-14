---
id: TC-3
title: Moving
verifies: [C5, C6]
---

Framework: GoogleTest.

**Given** wall in the project, used in Back and Front, and rib_t in Back.

**When** wall is moved to Back; rib_t is moved to the project; a new parameter is created without a choice of part.

**Then** the first is refused and names the use in Front; the second succeeds without a change of value; the new one is in the project.
