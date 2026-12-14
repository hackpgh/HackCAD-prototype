---
id: TC-4
title: A projected hole is a hole
verifies: [C6]
---

Framework: GoogleTest.

**Given** a 60 × 60 rectangle around a projected Ø22 circle.

**When** the regions are computed, then the circle is switched to construction and they are computed again.

**Then** there are two regions, and then one.
