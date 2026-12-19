---
id: A-EVAL-1.CR-3
target: A-EVAL-1
kind: correction
version: 0.17.2
date: 2026-12-19
issue: "#258"
summary: "audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250)"
from: 0c3c84ac0fba
to: f5cbd3f012fe
---

## Clauses

@ P2 replace
- provides: `preview(snapshot, feature, params)` — a coarse mesh of one edited feature against cached parents (not built yet)
+ provides: `Previewer` (`eval/preview.h`) — a ghost of what one command would make: only its step is computed, against the shapes before it, as a coarse mesh that is never kept; one job at a time, always the newest; through the C interface as `hc_request_preview` and `hc_take_preview`

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built** (#27, #28). `src/core/eval` has the cache (`cache.*`, at most 512 MB), the hash of a step (`key.*`), the plan from a document to bodies and steps (`plan.*`), the registry of step types and the guard that turns an exception into a failure of that step (`steps.*`; each type states its version, its function, the settings of its feature that are lengths and where its step goes in the plan, so that the plan and the parameters read a new type from its one entry, #224), the evaluator (`evaluator.*`) and the thread with its jobs (`worker.*`). Only one kind of job exists: the rebuild from the first changed step. The preview job, the pictures of the History bar and the fillet, hole and pattern types are not built; no step of a document yet takes a reference of a part except sketches (R-HIST-006). A step that fails keeps its settings and the last good shape of its body.
+**As built** (#27, #28). `src/core/eval` has the cache (`cache.*`, at most 512 MB), the hash of a step (`key.*`), the plan from a document to bodies and steps (`plan.*`), the registry of step types and the guard that turns an exception into a failure of that step (`steps.*`; each type states its version, its function, the settings of its feature that are lengths and where its step goes in the plan, so that the plan and the parameters read a new type from its one entry, #224), the evaluator (`evaluator.*`) and the thread with its jobs (`worker.*`). Two kinds of job exist. The rebuild runs from the first changed step. The preview (R-FEAT-008, `preview.*`, sped up in #247) is computed by a thread of its own, the `Previewer`: `request()` gives it a plan of one step with the bodies it uses and returns a number, an older request that waits or runs is dropped and what it makes is thrown away, and `take()` gives the ghost once. The ghost holds the coarse mesh (chord 0.5% of the body's diagonal, 20°), whether the mesh is the material a cut takes away, the check text, why the step cannot be built, how many steps were computed and the time taken; it is never stored in the cache as a result, and a step behind the rollback bar or without a shape gets no plan. The volume and box of the body before the step are kept from one preview to the next while the same body is being set, which is what makes a drag fast. The types registered are extrude, push_pull, revolve, sweep, loft, hole, fillet, chamfer, pattern, mirror, combine and the idler end (`steps.cpp`), their evaluation in `model_shapes`, `model_rounds`, `model_holes`, `model_patterns` and `model_mirrors`. The pictures of the History bar are drawn from the cached shapes through the view `step_shapes` (R-HIST-011). Steps of a document that take a reference of a part are the rounds, holes, patterns and mirrors as well as sketches (R-HIST-006). A step that fails keeps its settings and the last good shape of its body.
```
