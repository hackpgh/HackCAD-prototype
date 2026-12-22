---
id: TC-1
title: Five sketches in two parts
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** the parts Case (three sketches) and Board (two). One case sketch feeds two extrudes (reference overlays are not built yet); the others have no uses.

**When** the Sketches tab opens.

**Then** there are five cards, each with a thumbnail drawn, a name and a part; the extruded sketch reads "used 2 times" and the others "not used".
