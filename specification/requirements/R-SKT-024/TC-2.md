---
id: TC-2
title: Keep old
verifies: [C4]
---

Framework: GoogleTest.

**Given** a defined sketch whose width of 60 is changed to 50, which clashes.

**When** Keep old is chosen.

**Then** the width is 60, and no constraint was added or removed.
