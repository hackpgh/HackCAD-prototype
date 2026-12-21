---
id: TC-2
title: Tutorial models
verifies: [C1]
---

CI, core, with a mesh checker that shares no code with the exporter.

**Given** the finished models of the 3D print tutorials available at this stage.
**When** every printed body is exported in each preset and read by the checker; until tutorials bring models of their own, the models of the naming corpus stand for them.
**Then** the checker reports 0 disconnected edges, 0 degenerate facets and 0 reversed normals for every file.
