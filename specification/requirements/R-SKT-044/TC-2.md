---
id: TC-2
title: Reordering
verifies: [C4]
---

Framework: GoogleTest.

**Given** a linked instance at step 5 of Plate, whose source is projected from step 3.

**When** the instance is moved before step 3.

**Then** the move is refused with a reason that names step 3, and the order is unchanged.
