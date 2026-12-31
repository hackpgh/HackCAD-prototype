---
id: R-CAM-003.CR-2
target: R-CAM-003
kind: revision
version: pending
date: 2026-12-30
issue: "#95"
summary: "as built (#95): the simulation finds what could go wrong before a bit moves, plays the job in the view, estimates its run time and checks the grip; it names what it does not know"
from: c2438c829e01
to: 1c68e5158820
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -10,3 +10,3 @@
 
-A job has one zero. A place such as "top, front-left" is read on the blank as it lies in each setup, so after a flip it is again the corner in front on the left; a picked point stays where it is on the blank. The marker is dragged in the view or set in Job setup. No simulation exists yet; a simulation carries the key of the job it was made from, and the check says "out of date" when that key has changed (#95).
+A job has one zero. A place such as "top, front-left" is read on the blank as it lies in each setup, so after a flip it is again the corner in front on the left; a picked point stays where it is on the blank. The marker is dragged in the view or set in Job setup. A simulation carries the key of the job it was made from, and the check says "out of date" when that key has changed (#95).
 
```
