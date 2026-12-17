---
id: A-EVAL-1.CR-2
target: A-EVAL-1
kind: correction
version: 0.10.31
date: 2026-12-17
issue: "#224"
summary: "as built (#224): each step type states its sized fields and where its step goes in the plan; plan_of() and params::size_of() read them from the registry"
from: 767fa0da6191
to: 0c3c84ac0fba
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built** (#27, #28). `src/core/eval` has the cache (`cache.*`, at most 512 MB), the hash of a step (`key.*`), the plan from a document to bodies and steps (`plan.*`), the registry of step types and the guard that turns an exception into a failure of that step (`steps.*`), the evaluator (`evaluator.*`) and the thread with its jobs (`worker.*`). Only one kind of job exists: the rebuild from the first changed step. The preview job, the pictures of the History bar and the fillet, hole and pattern types are not built; no step of a document yet takes a reference of a part except sketches (R-HIST-006). A step that fails keeps its settings and the last good shape of its body.
+**As built** (#27, #28). `src/core/eval` has the cache (`cache.*`, at most 512 MB), the hash of a step (`key.*`), the plan from a document to bodies and steps (`plan.*`), the registry of step types and the guard that turns an exception into a failure of that step (`steps.*`; each type states its version, its function, the settings of its feature that are lengths and where its step goes in the plan, so that the plan and the parameters read a new type from its one entry, #224), the evaluator (`evaluator.*`) and the thread with its jobs (`worker.*`). Only one kind of job exists: the rebuild from the first changed step. The preview job, the pictures of the History bar and the fillet, hole and pattern types are not built; no step of a document yet takes a reference of a part except sketches (R-HIST-006). A step that fails keeps its settings and the last good shape of its body.
```
