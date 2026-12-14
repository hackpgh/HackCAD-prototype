---
id: TC-2
title: The 3D view is in the picture
verifies: [C1]
---

**Given** a project with one box in view, filling the centre.
**When** the window is captured.
**Then** the PNG is 1440 × 900, the pixel at the centre of the viewport has the box's colour and not the empty background, and two captures in a row are identical.
