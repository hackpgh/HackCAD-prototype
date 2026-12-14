---
id: TC-3
title: Corners that are not square
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** an equilateral triangle with sides of 60.

**When** a radius of 18 is requested for all corners, and then the proposed value.

**Then** the first is refused with 17.32 in a project that shows two decimals, and 17.32 is accepted.
