---
id: TC-5
title: The panel
verifies: [C1, C8]
---

Qt Test.

**Given** a sketch with two separate regions.

**When** E is pressed, both regions are clicked, "1/2 in + 2mm" is typed and Enter pressed in a millimetre project.

**Then** the panel says "2 regions", the distance is 14.7 mm, and one step appears in the history.
