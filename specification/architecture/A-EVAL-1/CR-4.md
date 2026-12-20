---
id: A-EVAL-1.CR-4
target: A-EVAL-1
kind: editorial
version: 0.19.8
date: 2026-12-19
issue: "#278"
summary: "audit (#278): test cases backfilled for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11 (tests of #263); A-EVAL-1 as built (Step::after, left_by, preview thread start), A-API-1 hc_wait_rebuild in tests, R-VIEW-002 release attribution"
from: f5cbd3f012fe
to: 61361fbd63e2
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built** (#27, #28). `src/core/eval` has the cache (`cache.*`, at most 512 MB), the hash of a step (`key.*`), the plan from a document to bodies and steps (`plan.*`), the registry of step types and the guard that turns an exception into a failure of that step (`steps.*`; each type states its version, its function, the settings of its feature that are lengths and where its step goes in the plan, so that the plan and the parameters read a new type from its one entry, #224), the evaluator (`evaluator.*`) and the thread with its jobs (`worker.*`). Two kinds of job exist. The rebuild runs from the first changed step. The preview (R-FEAT-008, `preview.*`, sped up in #247) is computed by a thread of its own, the `Previewer`: `request()` gives it a plan of one step with the bodies it uses and returns a number, an older request that waits or runs is dropped and what it makes is thrown away, and `take()` gives the ghost once. The ghost holds the coarse mesh (chord 0.5% of the body's diagonal, 20°), whether the mesh is the material a cut takes away, the check text, why the step cannot be built, how many steps were computed and the time taken; it is never stored in the cache as a result, and a step behind the rollback bar or without a shape gets no plan. The volume and box of the body before the step are kept from one preview to the next while the same body is being set, which is what makes a drag fast. The types registered are extrude, push_pull, revolve, sweep, loft, hole, fillet, chamfer, pattern, mirror, combine and the idler end (`steps.cpp`), their evaluation in `model_shapes`, `model_rounds`, `model_holes`, `model_patterns` and `model_mirrors`. The pictures of the History bar are drawn from the cached shapes through the view `step_shapes` (R-HIST-011). Steps of a document that take a reference of a part are the rounds, holes, patterns and mirrors as well as sketches (R-HIST-006). A step that fails keeps its settings and the last good shape of its body.
+**As built** (#27, #28). `src/core/eval` has the cache (`cache.*`, at most 512 MB), the hash of a step (`key.*`), the plan from a document to bodies and steps (`plan.*`), the registry of step types and the guard that turns an exception into a failure of that step (`steps.*`; each type states its version, its function, the settings of its feature that are lengths and where its step goes in the plan, so that the plan and the parameters read a new type from its one entry, #224), the evaluator (`evaluator.*`) and the thread with its jobs (`worker.*`). Two kinds of job exist. The rebuild runs from the first changed step. The preview (R-FEAT-008, `preview.*`, sped up in #247) is computed by a thread of its own, the `Previewer`: `request()` gives it a plan of one step with the bodies it uses and returns a number, an older request that waits or runs is dropped and what it makes is thrown away, and `take()` gives the ghost once. The ghost holds the coarse mesh (chord 0.5% of the body's diagonal, 20°), whether the mesh is the material a cut takes away, the check text, why the step cannot be built, how many steps were computed and the time taken; it is never stored in the cache as a result, and a step behind the rollback bar or without a shape gets no plan. The volume and box of the body before the step are kept from one preview to the next while the same body is being set, which is what makes a drag fast. The types registered are extrude, push_pull, revolve, sweep, loft, hole, fillet, chamfer, pattern, mirror, combine and the idler end (`steps.cpp`), their evaluation in `model_shapes`, `model_rounds`, `model_holes`, `model_patterns` and `model_mirrors`. The pictures of the History bar are drawn from the cached shapes through the view `step_shapes` (R-HIST-011). Steps of a document that take a reference of a part are the rounds, holes, patterns and mirrors as well as sketches (R-HIST-006). A step that fails keeps its settings and the last good shape of its body. A step may name, in `Step::after`, other steps of the plan whose body it needs as they left it, and the evaluator keeps the body that every step built (`after_`) and hands it over as `Inputs::left`, read with `model_steps::left_by()`; a sketch on a face uses this to find its face on the body as the last step before the sketch left it (R-SKT-006 C1, #276), and a step whose named step is not built yet is outdated, naming it. If the thread of the previewer cannot start, `request()` calls the listener, as the worker does, so that the shell shows the failure (#259).
```
