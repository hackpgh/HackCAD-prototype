---
id: R-HIST-004.CR-2
target: R-HIST-004
kind: correction
version: 0.17.2
date: 2026-12-19
issue: "#258"
summary: "audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250)"
from: 2a70546b440d
to: b4de35d1cfa3
---

## Clauses

(none)

## Files

```diff
--- a/TC-5.md
+++ b/TC-5.md
@@ -3,3 +3,3 @@
 title: No face without a name
-verifies: [C8, C9]
+verifies: [C8, C9, C12]
 ---
@@ -12,2 +12,2 @@
 
-**Then** no real step type leaves a face unnamed or weak in its small part. The test step yields a weak name such as `teststep-1/unnamed#1` and a log line.
+**Then** no real step type leaves a face unnamed or weak in its small part. Where a name would be built from a list of names longer than 256 characters, as in the 40 fillets of GoogleTest `names.of_rounded_edges_and_corners`, the list is a checksum and the name stays under 400 characters (C12). The test step yields a weak name such as `teststep-1/unnamed#1` and a log line.
```
