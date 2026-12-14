---
id: TC-2
title: Sizes stay free
verifies: [C5]
---

Framework: GoogleTest.

**Given** a rectangle with no sizes.

**When** Lock position is applied.

**Then** width and height are still reported as free, and the position is not.
