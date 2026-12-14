---
id: TC-3
title: Order and operation
verifies: [C5, C6]
---

Qt Test.

**Given** three profiles picked in the order Z 0, Z 60, Z 30, and a block that the shape touches.

**When** the third is moved up in the list with Alt+Up, Join is chosen and Enter pressed.

**Then** the ghost no longer folds back, and the result is one body with the block.
