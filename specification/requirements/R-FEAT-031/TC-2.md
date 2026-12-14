---
id: TC-2
title: Too thin, too narrow
verifies: [C3, C4]
---

GoogleTest.

**Given** the same shells and a 0.4 mm nozzle.

**When** thickness 0.3 is used; then 0.8 with a 2 mm gap.

**Then** the first is refused and names 0.4 mm; the second names a gap of 2.56 mm.
