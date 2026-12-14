---
id: TC-2
title: Detail comes back and outlines hold
verifies: [C3, C4]
---

**Given** the same scene.
**When** the camera stops, and a picture is taken 500 ms later; and each lighter mesh is drawn alone at the distance where it is first used.
**Then** the still picture equals one drawn with lighter meshes turned off, and each outline differs from the full mesh by at most 1 pixel.
