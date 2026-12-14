---
id: TC-3
title: An impossible set leaves geometry alone
verifies: [C4]
---

Framework: GoogleTest.

**Given** a line locked at (0,0) and (50,4) with a horizontal rule added.

**When** it is solved.

**Then** the status is `failed`, and every coordinate is bit-identical to the input.
