---
id: TC-4
title: One drag is one undo
verifies: [C5]
---

Framework: GoogleTest.

**Given** a free point at (0,0).

**When** it is dragged through 30 positions to (40,10) and undo runs once.

**Then** the point is back at (0,0).
