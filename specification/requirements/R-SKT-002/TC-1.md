---
id: TC-1
title: Counts for single entities
verifies: [C1]
---

Framework: GoogleTest.

**Given** five sketches, each with a single unconstrained point, line, circle, arc or ellipse.

**When** each is solved.

**Then** the reported counts are 2, 4, 3, 5 and 5, and each state is `free`.
