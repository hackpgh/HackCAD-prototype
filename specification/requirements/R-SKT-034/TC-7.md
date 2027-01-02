---
id: TC-7
title: No room for the corners, and room again
verifies: [C10, C11]
---

Framework: GoogleTest.

**Given** the same plate with all corners at 20, once Round and once Chamfer.

**When** the height is set to 30 and back to 60, and both are undone.

**Then** at 30 the corners have 15, and the body says that the corners are larger than fits; at 60 and after undo the body has its first volume again.
