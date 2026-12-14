---
id: TC-3
title: A slow change fails in CI
verifies: [C3, C5]
---

**Given** a trial branch that adds a 5 ms sleep to each sketch solve.
**When** it is pushed.
**Then** the benchmark job fails for `sketch_solve_200` after a second run confirms it, and the summary table shows both medians, the change and the 16 ms budget.
