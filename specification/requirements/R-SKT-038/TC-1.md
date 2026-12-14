---
id: TC-1
title: Five sketches in two parts
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** the parts Case (three sketches) and Board (two). One case sketch feeds an extrude and is shown as a reference in a board sketch; one has no uses.

**When** the Sketches tab opens.

**Then** there are five cards with a thumbnail, a name and a part; those two cards read "Used 2 times" and "Not used".
