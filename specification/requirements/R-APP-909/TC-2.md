---
id: TC-2
title: The three cases measure real models
verifies: [C1]
---

Framework: GoogleTest, the programs `sketch_benchmark`, `preview_benchmark` and `rebuild_benchmark`.

**Given** an optimised build.
**When** the three programs run.
**Then** `build/<preset>/benchmarks` has `sketch_drag_200.json`, `preview_extrude_200.json` and `rebuild_50.json` (and `rebuild_50_first_step.json`, `rebuild_50_last_step.json` without a budget), each with `median_ms`, `p95_ms` and `budget_ms`; the sketch has 200 entities and 320 constraints and every drag step is solved, every preview returns a mesh of the extrude on a body of at least 200 faces, and the rebuilt part has 50 steps, all up to date. A build with sanitizers or without optimisation writes no result.
