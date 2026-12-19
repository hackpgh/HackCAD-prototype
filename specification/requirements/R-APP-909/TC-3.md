---
id: TC-3
title: A slow change fails in CI
verifies: [C3, C5]
---

**Given** a trial version that adds a 5 ms sleep to each drag step of the solver.
**When** it is pushed, or `tools/benchmarks.py run` compares its build with a build of the version before on one computer.
**Then** the comparison fails for `sketch_drag_200` after a second run confirms it, naming the case and the percentage, and the summary table shows both medians, the change and the 16 ms budget.
