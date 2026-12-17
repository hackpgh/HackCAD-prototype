---
id: A-API-1.CR-9
target: A-API-1
kind: correction
version: 0.10.18
date: 2026-12-16
issue: "#186"
summary: "as built (#186): each core module offers its commands and views as tables, joined from the list of modules in src/core/modules.cpp"
from: 71fb0fc0b112
to: 93330ae99e1d
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** `include/hackcad/` holds the header; `hc_wait_rebuild` and `hc_on_rebuild` are for callers that have no window or that must be woken. Views are the read-only JSON queries behind `hc_query`, for instance `sketch_clash` and `sketch_rule` for conflicts, `rebuild` for the state of the steps and `sketch_face` and `sketch_projection`, which are refused at once while a rebuild runs. The views that answer what a sketch command would do (`sketch_shape`, `sketch_edit`, `sketch_rule`, `sketch_clash`) work the formulas out and read the sketch in one shared opening, and answer with the same `problem` as the commands refuse with (#180).
+**As built.** `include/hackcad/` holds the header; `hc_wait_rebuild` and `hc_on_rebuild` are for callers that have no window or that must be woken. Views are the read-only JSON queries behind `hc_query`, for instance `sketch_clash` and `sketch_rule` for conflicts, `rebuild` for the state of the steps and `sketch_face` and `sketch_projection`, which are refused at once while a rebuild runs. The views that answer what a sketch command would do (`sketch_shape`, `sketch_edit`, `sketch_rule`, `sketch_clash`) work the formulas out and read the sketch in one shared opening, and answer with the same `problem` as the commands refuse with (#180). Each module offers its views as a table `views()` beside its commands, and the views of `hc_query` are joined from the modules listed in `src/core/modules.cpp` (#186); the tests take the views from that registry and each module's examples of its commands from `tests/core/examples/`, so neither keeps a list of names of its own.
```
