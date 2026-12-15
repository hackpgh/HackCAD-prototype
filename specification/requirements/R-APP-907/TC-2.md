---
id: TC-2
title: The 3D view is in the picture
verifies: [C1]
---

**Given** a project with one box in view, filling the centre, and an empty project.
**When** the window is captured.
**Then** the PNG is 1440 × 900, more than a fifth of the viewport's pixels differ from the empty project's picture, and two captures in a row are identical.
