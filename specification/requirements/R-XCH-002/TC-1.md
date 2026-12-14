---
id: TC-1
title: Good and bad meshes
verifies: [C1, C2, C3, C4]
---

GoogleTest, core.

**Given** a closed cube "Good"; a cube "Holed" with one triangle removed; a cube "Flipped" with one triangle turned round; and a cube "Gap" whose vertices on one face are 0.0005 mm off.
**When** they are exported together.
**Then** files are written for "Good" and "Gap" only; "Holed" is reported with 3 open edges and their positions; and "Flipped" is reported.
