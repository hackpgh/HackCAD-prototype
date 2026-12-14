---
id: TC-3
title: Change the project's units
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** a millimetre project with wall = 2, which a shell uses, and travel = 500 and rail_len = travel + 100, which an extrude uses.

**When** the units are changed to inches, and then 3 is typed for a new parameter gap used as a length.

**Then** wall measures 2 mm and rail_len 600 mm; wall's field shows "2 mm"; gap is 76.2 mm.
