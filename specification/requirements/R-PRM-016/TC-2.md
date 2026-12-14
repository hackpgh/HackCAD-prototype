---
id: TC-2
title: Values in names
verifies: [C3, C4]
---

Framework: GoogleTest.

**Given** a variant named "Big/Deep" with wall = 1.2, grid = 42.000, d = 1/3 and magnets = yes.

**When** {variant}_{wall}_{grid}_{d}_{magnets} is resolved.

**Then** the result is Big-Deep_1.2_42_0.33_yes.
