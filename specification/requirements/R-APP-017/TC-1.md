---
id: TC-1
title: The suggested value works
verifies: [C1, C2, C3]
---

GoogleTest, core.

**Given** a 20 × 20 × 3 mm plate whose four top edges have a 4 mm fillet, and a 10 mm cube with a shell of 6 mm wall.
**When** the coach's message is requested for each, and its first fix is applied.
**Then** each message names the feature and contains the measured 3 mm and 10 mm; the suggestion is a multiple of 0.5 mm below the failing value; the feature builds with it and fails with 0.5 mm more; and each answer arrives within 1 s.
