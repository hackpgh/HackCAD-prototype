---
id: A-EVAL-1.CR-1
target: A-EVAL-1
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 8f0073feb2cb
to: 767fa0da6191
---

## Clauses

@ P2 edit
~ provides: `preview(snapshot, feature, params)` — a coarse mesh of one edited feature against cached parents{+ (not built yet)+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 The built-in feature types live here: sketch-based solids, fillets, holes, patterns, fits, decoration, print features and casting states. Other modules register more types through the same interface. The cached result of every step also feeds the History bar pictures and the "final result while sketching" view.
+
+**As built** (#27, #28). `src/core/eval` has the cache (`cache.*`, at most 512 MB), the hash of a step (`key.*`), the plan from a document to bodies and steps (`plan.*`), the registry of step types and the guard that turns an exception into a failure of that step (`steps.*`), the evaluator (`evaluator.*`) and the thread with its jobs (`worker.*`). Only one kind of job exists: the rebuild from the first changed step. The preview job, the pictures of the History bar and the fillet, hole and pattern types are not built; no step of a document yet takes a reference of a part except sketches (R-HIST-006). A step that fails keeps its settings and the last good shape of its body.
```
