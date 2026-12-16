---
id: TC-4
title: Copies
verifies: [C10]
---

GoogleTest `names.of_copies`.

**Given** the part of TC-1 repeated 3 × 2 without merging.

**When** it is evaluated, and then the count becomes 4 × 2.

**Then** the copy at 2,1 has faces that begin with `pattern-2/2,1/extrude-1/`, and they keep these names after the change.
