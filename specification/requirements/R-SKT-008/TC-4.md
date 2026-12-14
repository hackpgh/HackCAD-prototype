---
id: TC-4
title: No size, no shape
verifies: [C9]
---

Framework: GoogleTest.

**Given** an empty sketch.

**When** a rectangle is requested with both corners at (5,5), and a circle with radius 0.

**Then** both are refused, and the sketch is empty.
