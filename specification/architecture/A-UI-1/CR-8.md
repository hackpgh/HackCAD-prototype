---
id: A-UI-1.CR-8
target: A-UI-1
kind: correction
version: 0.10.23
date: 2026-12-16
issue: "#183"
summary: "as built (#183): background work of the shell goes through LatestJob (latest_job.h); Project's read functions assert the window's thread (window_thread.h)"
from: 39bc39c7d402
to: 3746f9d0d3d4
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -12,2 +12,2 @@
 
-The cards (P9) are the conflict card (`sketch_clash_card.*`, R-SKT-023 and R-SKT-024), the repair card (`repair_card.*`, `repair_mode.*`, R-HIST-006) and the strip with its Fix button (`rebuild_mode.*`, R-HIST-003); the label of the bottom view and its ghosts of the top come from `bottom_view.*` (R-VIEW-004), whose search runs on a thread of its own and whose result is dropped when the scene has changed since. The model that the shell shows is held by `project.*`, which alone copies what the core's events say; the core's rebuild thread wakes it with `hc_on_rebuild`, and the window reads the events on its own thread.
+The cards (P9) are the conflict card (`sketch_clash_card.*`, R-SKT-023 and R-SKT-024), the repair card (`repair_card.*`, `repair_mode.*`, R-HIST-006) and the strip with its Fix button (`rebuild_mode.*`, R-HIST-003); the label of the bottom view and its ghosts of the top come from `bottom_view.*` (R-VIEW-004), whose search runs on a thread of its own and whose result is dropped when the scene has changed since. The model that the shell shows is held by `project.*`, which alone copies what the core's events say; the core's rebuild thread wakes it with `hc_on_rebuild`, and the window reads the events on its own thread, which `onWindowThread()` (`window_thread.h`) asserts in each of its read functions. Work that the shell itself starts beside the window goes through one template, `LatestJob` (`latest_job.h`, #183), which keeps K6 for it: `start()` cancels the job before it, the work gets its input and a token and touches nothing of the window's, and the result is handed over on the window's thread, once, only when no newer `start()` or `cancel()` came and the owner's `isCurrent()` still holds for the input it was made for; no thread is detached, the destructor joins them. The bottom view is its first user.
```
