---
id: A-API-1.CR-8
target: A-API-1
kind: editorial
version: 0.10.17
date: 2026-12-16
issue: "#180"
summary: "as built (#180): the commands and views of sketches share their argument helpers and their opening"
from: 277622fcd96c
to: 71fb0fc0b112
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** `include/hackcad/` holds the header; `hc_wait_rebuild` and `hc_on_rebuild` are for callers that have no window or that must be woken. Views are the read-only JSON queries behind `hc_query`, for instance `sketch_clash` and `sketch_rule` for conflicts, `rebuild` for the state of the steps and `sketch_face` and `sketch_projection`, which are refused at once while a rebuild runs.
+**As built.** `include/hackcad/` holds the header; `hc_wait_rebuild` and `hc_on_rebuild` are for callers that have no window or that must be woken. Views are the read-only JSON queries behind `hc_query`, for instance `sketch_clash` and `sketch_rule` for conflicts, `rebuild` for the state of the steps and `sketch_face` and `sketch_projection`, which are refused at once while a rebuild runs. The views that answer what a sketch command would do (`sketch_shape`, `sketch_edit`, `sketch_rule`, `sketch_clash`) work the formulas out and read the sketch in one shared opening, and answer with the same `problem` as the commands refuse with (#180).
```
