---
id: TC-2
title: Replace by its value
verifies: [C3, C4, C6]
---

Framework: GoogleTest.

**Given** the same project.

**When** wall is deleted with the first choice, and then undo runs once.

**Then** inner's formula is width - 2 * 2 mm, the shell is 2 thick and no volume changed; after the undo wall exists with its two uses.
