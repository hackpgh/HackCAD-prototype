---
id: TC-5
title: No length is carried over
verifies: [C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a three-bit job whose tools stick out by 20, 30 and 45 mm.

**When** it is posted in both modes, and then with the lengths changed to 45, 20 and 30 mm.

**Then** the files hold no tool length or offset command outside the block, and the coordinates are the same for both sets of lengths.
