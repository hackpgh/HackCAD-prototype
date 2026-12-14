---
id: TC-2
title: Strain limit
verifies: [C3, C4]
---

GoogleTest.

**Given** thickness 1.6 mm and overlap 0.8 mm; a box only 8 mm high.

**When** the hooks are made in a 30 mm high box and in the low one.

**Then** the length is at least 9.80 mm; in the low box the step is refused, and the suggested overlap builds there.
