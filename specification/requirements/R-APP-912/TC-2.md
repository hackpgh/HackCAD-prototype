---
id: TC-2
title: Detail comes back and outlines hold
verifies: [C3, C4]
---

**Given** the same scene, seen from 50, 120 and 400 mm; and one ball of 10,000 triangles with each of its lighter meshes (Qt Test `viewport_detail_test`).
**When** the camera stops, and the view is drawn once it has stood still for 250 ms (`Viewport::SETTLE_MS`); and each lighter mesh is drawn alone at the distance where it is first used, and so is the full mesh.
**Then** the still frame draws no lighter mesh and all 2,000,000 triangles, as a frame with lighter meshes turned off; and no pixel of a lighter mesh's outline is more than 1 pixel from the full mesh's outline.
