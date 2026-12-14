---
id: TC-3
title: Fixed, and never free
verifies: [C5]
---

Framework: GoogleTest.

**Given** an empty sketch with a projected line.

**When** the freedom is read, and the line is dragged by 10 mm.

**Then** the count is 0 and the line has not moved.
