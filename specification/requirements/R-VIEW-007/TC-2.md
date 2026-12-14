---
id: TC-2
title: Picking through
verifies: [C3, C5]
---

Qt Test, shell.

**Given** the same model with nothing selected.
**When** the centre is clicked in shaded mode, and three times in x-ray; then the mode changes to shaded and an STL is exported.
**Then** the first click selects the housing's face; the x-ray clicks select the housing, then a face of the bearing, then the one behind it; the selection survives the change of mode; and the STL equals one exported in x-ray.
