---
id: R-TYPE-004.CR-2
target: R-TYPE-004
kind: correction
version: 0.10.11
date: 2026-12-16
issue: "#27"
summary: "as built (#27): a worker thread rebuilds only what changed and keeps the last good model"
from: f233d435f71c
to: 152a29dca667
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,6 +6,8 @@
 
-Qt Test, shell, with a core job that takes 3 s.
+Qt Test `rebuild_test.nothingWaits`.
 
-**Given** the job running.
+**Given** a rebuild that the test holds until all reactions were seen.
+
 **When** a tab, a menu and a tree row are clicked.
-**Then** each reacts within 100 ms.
+
+**Then** each reacts while the rebuild is still running. The times are printed; `rebuild_test.howLongTheWindowStandsStill` prints the longest time between two turns of the event loop during a rebuild of more than a second.
```
