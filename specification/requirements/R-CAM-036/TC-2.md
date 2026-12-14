---
id: TC-2
title: Double-sided
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a board with a pad on both sides at (10, 8) in a blank 40 mm deep in Y.

**When** the job is made.

**Then** setup A holds the pins and top isolation, setup B the rest, and the bottom pad is concentric with the hole within 0.05 mm.
