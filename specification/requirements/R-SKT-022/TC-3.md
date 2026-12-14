---
id: TC-3
title: To a projected hole
verifies: [C3, C6]
---

Framework: GoogleTest.

**Given** a circle of set diameter and the projected centre of a motor hole, both selected.

**When** Lock position is applied, and the motor moves by 5 mm in X.

**Then** the circle moves by 5 mm with it, and the row reads "Position is locked to Motor hole 1".
