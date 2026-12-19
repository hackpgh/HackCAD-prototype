---
id: TC-3
title: A polygon from before
verifies: [C9]
---

Qt Test, core.

**Given** a project saved before polygons kept their count, with a pentagon drawn by the Polygon tool and a closed chain of five lines that are not equal.

**When** each is selected in the open sketch.

**Then** the pentagon shows the Polygon section with Sides 5 and its width; the uneven chain shows none.
