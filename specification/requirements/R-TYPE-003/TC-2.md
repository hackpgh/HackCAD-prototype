---
id: TC-2
title: Toaster and slider step 1
verifies: [C3, C5]
---

Qt Test, shell (SRC-24#p2, step 1; SRC-27#p2, step 1).

**Given** the start screen.
**When** "3D print" is chosen with "+ Motion" and "+ Electronics", and `flying-toaster` is created.
**Then** "+ 3D print" was not offered; the type is 3D print; both sets are on; and the units are millimetres.
