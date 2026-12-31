---
id: R-CAM-024.CR-1
target: R-CAM-024
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96): the whole job is posted from the moves that were simulated, further reasons to refuse, two kinds of controller with only commands they know, a tap only with a reversing spindle, and what is not confirmed about a stop"
from: 79191250ccc1
to: 5c02c0d789f9
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -18,2 +18,4 @@
 
+**As built.** The moves of a file are the moves that were simulated, with the way up, across and down between the cuts, so the simulation also looks at those. The highest point of the stock at a place is taken as the top of the blank as it came, also where an earlier cut took wood away. That costs some time and never makes a fast move lower. When a file with the same name is there, the member can replace it, take a new name or cancel. A file is checked by reading it back; that finds an error of HackCAD, not a machine that is set up otherwise than its profile says.
+
 **Verification.** GoogleTest posts a range of jobs and inspects the text with the separate interpreter; a faulty writer is simulated to show that nothing is saved. The manual test runs the first file in air. An independent reader of any posted file finds no rapid movement below the safe height except straight up or down, and ends with the spindle off.
```
