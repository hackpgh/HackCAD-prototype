---
id: R-SKT-037.CR-2
target: R-SKT-037
kind: correction
version: 0.17.2
date: 2026-12-19
issue: "#258"
summary: "audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250)"
from: c087adea823d
to: f1e3842c40d1
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,6 +3,6 @@
 title: A part made here
-verifies: [C2, C8]
+verifies: [C1, C2, C8]
 ---
 
-Framework: GoogleTest.
+Framework: GoogleTest (named_features_test, "R-SKT-037 TC-2"); it also checks C1: the list is the named features the part defines.
 
```
