---
id: TC-4
title: Hide, remove, move
verifies: [C6, C8]
---

Framework: GoogleTest.

**Given** the constrained sketch.

**When** the reference is hidden and the window moves by 3; then it is shown, turned by 90°, and finally removed.

**Then** the rectangle follows while hidden; after the turn the window is 35 × 50; after the removal the rectangle keeps its place and has a free position.
