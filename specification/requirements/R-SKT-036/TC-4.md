---
id: TC-4
title: The shape shrinks later
verifies: [C5]
---

Framework: GoogleTest.

**Given** the rectangle with all corners at 50.

**When** the height becomes 80.

**Then** the height is 80, and the group has the error "Largest that fits: 40".
