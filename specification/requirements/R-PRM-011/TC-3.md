---
id: TC-3
title: A clash
verifies: [C4, C5]
---

Framework: Qt Test.

**Given** a target with grid = 25, and the set grid = 42, cell = grid * 2.

**When** it is pasted three times from the start, once with each choice.

**Then** Keep mine gives grid 25 and cell 50; Use theirs gives 42 and 84; Add as a new name gives grid 25, grid_2 42, and cell = grid_2 * 2 = 84. Keep mine was preselected.
