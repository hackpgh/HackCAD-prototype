---
id: TC-1
title: The comparison applies both limits
verifies: [C2, C3, C4]
---

**Given** result files with `sketch_solve_200` at 10.0 ms before, and after at 10.9 ms, at 11.2 ms, and at 17 ms; and a case that exists only after, at 50 ms with a budget of 100 ms.
**When** `tools/bench_compare.py` compares them with a limit of 10%.
**Then** 10.9 passes, 11.2 fails with `+12%`, 17 fails as over budget, and the last case is listed as new and passes.
