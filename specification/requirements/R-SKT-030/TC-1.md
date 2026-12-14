---
id: TC-1
title: The T-track slot
verifies: [C1, C2, C5]
---

Framework: Qt Test.

**Given** a sketch in inches on a 20 × 14 in face, with the Rectangle tool.

**When** the mouse drags from the front edge to the back edge, and 3/4, Tab, 2 1/2 and Enter are typed.

**Then** the slot's edges are 2.125 in and 2.875 in from the left edge, and the dimension of 2.5 in ends on the centre line.
