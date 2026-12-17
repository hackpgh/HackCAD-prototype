---
id: A-API-1.CR-7
target: A-API-1
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 37a1fb5bf3fd
to: 277622fcd96c
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 Commands that only change intent return at once. Geometry is computed on the core's worker threads and announced later by events, so a shell polls events from its own loop, when the core has woken it, and never waits inside a call. Shapes, meshes and measures change for the caller only with those events. The contract tests call these functions directly and check every command and event against the schema (SRC-15#p59).
+
+**As built.** `include/hackcad/` holds the header; `hc_wait_rebuild` and `hc_on_rebuild` are for callers that have no window or that must be woken. Views are the read-only JSON queries behind `hc_query`, for instance `sketch_clash` and `sketch_rule` for conflicts, `rebuild` for the state of the steps and `sketch_face` and `sketch_projection`, which are refused at once while a rebuild runs.
```
