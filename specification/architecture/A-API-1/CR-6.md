---
id: A-API-1.CR-6
target: A-API-1
kind: correction
version: 0.10.11
date: 2026-12-16
issue: "#27"
summary: "as built (#27): a worker thread rebuilds only what changed and keeps the last good model"
from: 1a04b90251ec
to: 37a1fb5bf3fd
---

## Clauses

@ P18 insert after U20
+ provides: `hc_on_rebuild` and `hc_wait_rebuild` — wake the thread of a shell when a rebuild has news, and wait for a rebuild up to a given time, for callers without a window
@ K5 edit
~ `hc_execute` MUST NOT block on a geometry rebuild; the result is announced by an [-event-]{+event. Only a command that names a face or an edge of a body waits for one, for at most 100 ms, and then returns `HC_BUSY`+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,2 @@
 
-Commands that only change intent return at once. Geometry is computed on the core's worker threads and announced later by events, so a shell polls events from its own loop and never waits inside a call. The contract tests call these functions directly and check every command and event against the schema (SRC-15#p59).
+Commands that only change intent return at once. Geometry is computed on the core's worker threads and announced later by events, so a shell polls events from its own loop, when the core has woken it, and never waits inside a call. Shapes, meshes and measures change for the caller only with those events. The contract tests call these functions directly and check every command and event against the schema (SRC-15#p59).
```
