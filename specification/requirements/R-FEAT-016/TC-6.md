---
id: TC-6
title: Warnings
verifies: [C8]
---

Qt Test.

**Given** a 10 mm plate and the Hole tool with a depth of 12 mm.

**When** the top is clicked, then a position beside the plate is typed.

**Then** first "Breaks through the other side" in amber and OK is possible; then the ghost is red with "This hole misses the part" and OK is off.
