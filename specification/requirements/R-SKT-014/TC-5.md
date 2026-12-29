---
id: TC-5
title: Break one link
verifies: [C8]
---

Framework: GoogleTest, `sketch_pattern.a_copy_is_broken_out`.

**Given** the four-hole pattern.

**When** the copy at (31,31) is broken out, and the original's diameter becomes 6.

**Then** three circles are Ø6, and the one at (31,31) keeps its size and is reported as free.
