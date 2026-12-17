---
id: A-UI-1.CR-9
target: A-UI-1
kind: revision
version: 0.10.26
date: 2026-12-17
issue: "#177"
summary: "as built (#177): the conflict card opens with the first way out and the other ways are looked for beside the window (R-SKT-023 C8 and TC-7, DLG-SKETCH-03 E7 and S3, A-API-1 P19 views read apart, A-UI-1 the card as LatestJob's second user)"
from: 3746f9d0d3d4
to: 78ce087718c3
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -12,2 +12,2 @@
 
-The cards (P9) are the conflict card (`sketch_clash_card.*`, R-SKT-023 and R-SKT-024), the repair card (`repair_card.*`, `repair_mode.*`, R-HIST-006) and the strip with its Fix button (`rebuild_mode.*`, R-HIST-003); the label of the bottom view and its ghosts of the top come from `bottom_view.*` (R-VIEW-004), whose search runs on a thread of its own and whose result is dropped when the scene has changed since. The model that the shell shows is held by `project.*`, which alone copies what the core's events say; the core's rebuild thread wakes it with `hc_on_rebuild`, and the window reads the events on its own thread, which `onWindowThread()` (`window_thread.h`) asserts in each of its read functions. Work that the shell itself starts beside the window goes through one template, `LatestJob` (`latest_job.h`, #183), which keeps K6 for it: `start()` cancels the job before it, the work gets its input and a token and touches nothing of the window's, and the result is handed over on the window's thread, once, only when no newer `start()` or `cancel()` came and the owner's `isCurrent()` still holds for the input it was made for; no thread is detached, the destructor joins them. The bottom view is its first user.
+The cards (P9) are the conflict card (`sketch_clash_card.*`, R-SKT-023 and R-SKT-024), the repair card (`repair_card.*`, `repair_mode.*`, R-HIST-006) and the strip with its Fix button (`rebuild_mode.*`, R-HIST-003); the label of the bottom view and its ghosts of the top come from `bottom_view.*` (R-VIEW-004), whose search runs on a thread of its own and whose result is dropped when the scene has changed since. The model that the shell shows is held by `project.*`, which alone copies what the core's events say; the core's rebuild thread wakes it with `hc_on_rebuild`, and the window reads the events on its own thread, which `onWindowThread()` (`window_thread.h`) asserts in each of its read functions. Work that the shell itself starts beside the window goes through one template, `LatestJob` (`latest_job.h`, #183), which keeps K6 for it: `start()` cancels the job before it, the work gets its input and a token and touches nothing of the window's, and the result is handed over on the window's thread, once, only when no newer `start()` or `cancel()` came and the owner's `isCurrent()` still holds for the input it was made for; no thread is detached, the destructor joins them. The bottom view is its first user; the conflict card is the second (`sketch_rules.*`, #177): the card opens with the first way out, which the window reads at once, and the other ways are read with `hc_read_apart` on a job whose input is the number of the question and the copy that the core took; it counts only while that question is open, a choice or Esc cancels it, and the ways that come are added to the card without moving the focus.
```
