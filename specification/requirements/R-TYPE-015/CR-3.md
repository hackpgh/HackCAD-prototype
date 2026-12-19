---
id: R-TYPE-015.CR-3
target: R-TYPE-015
kind: correction
version: 0.17.2
date: 2026-12-19
issue: "#258"
summary: "audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250)"
from: c74de1d1f58f
to: 75d44e6c7484
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -8,3 +8,3 @@
 
-Opening a craft group while "All crafts" is open first showed only its header: the eleven common tools of All crafts come first and took the row, so every tool of the group went into "More ▾" (#255). A group opened by its header now shrinks the open groups before it, the nearest first, until its tools are on the bar (C8).
+Opening a craft group while "All crafts" is open first showed only its header: the eleven common tools of All crafts come first and took the row, so every tool of the group went into "More ▾" (#255). A group opened by its header now shrinks the open groups before it, the nearest first, until its tools are on the bar (C8). The change of C8 was recorded in CR-2 for #255 and released in specification 0.14.11, the release of #250; the code is of #255.
 
```
