---
id: TC-4
title: Between placed parts
verifies: [C6, C7]
---

GoogleTest, core.

**Given** two instances of a 10 mm cube, the second moved 10.2 mm along X, then 10 mm, then 9 mm.
**When** the two facing sides are measured each time, and then the nearest faces of the two bodies at 9 mm.
**Then** the gap is 0.2 mm; then 0 and "touching"; then the facing sides give 1 mm and the result says that the bodies share volume.
