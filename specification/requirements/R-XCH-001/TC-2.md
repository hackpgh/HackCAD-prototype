---
id: TC-2
title: Presets on a cylinder
verifies: [C3, C7]
---

GoogleTest, core.

**Given** a cylinder of radius 10 mm and height 20 mm.
**When** it is exported in the three presets, and the counts are requested beforehand.
**Then** no point of a mesh is further from the true surface than 0.25, 0.1 and 0.02 mm; neighbouring facet normals differ by at most 30°, 15° and 5°; the counts rise from Draft to Fine; and the announced counts and sizes equal those of the files.
