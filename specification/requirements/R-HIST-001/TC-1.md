---
id: TC-1
title: Only the changed step and later ones are evaluated
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** a part with sketch S1 (40 × 30 mm), Extrude 1 (10 mm), Fillet 2 (2 mm on the four vertical edges) and Shell 3 (1 mm, top open), evaluated once.

**When** the fillet radius is set to 3 mm and the part is evaluated; then it is set back to 2 mm and evaluated again.

**Then** the first evaluation runs Fillet 2 and Shell 3 only. The second runs no step at all, and the result equals the first one.
