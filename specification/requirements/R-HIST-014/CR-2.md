---
id: R-HIST-014.CR-2
target: R-HIST-014
kind: correction
version: 0.17.2
date: 2026-12-19
issue: "#258"
summary: "audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250)"
from: 7e5c068e4909
to: ccd3362df659
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-**As built (#34).** A chip finishes the sketch before it opens the step's panel, since one tool works at a time, and opens the sketch again when the panel closes with OK or Cancel; the change made in the panel is its own undo step. A red chip gives its reason beside the chips and in its tooltip, without Fix yet (SCR-MODEL-04 I4). Shell does not exist yet, so the tests use a Pattern and a pocket where the test cases name Shell 1.
+**As built (#34).** A chip finishes the sketch before it opens the step's panel, since one tool works at a time, and opens the sketch again when the panel closes with OK or Cancel; the change made in the panel is its own undo step. A red chip gives its reason beside the chips and in its tooltip, without Fix yet (SCR-MODEL-04 I4). Shell does not exist yet, so the tests use a Pattern and a pocket where the test cases name Shell 1. CR-1 was recorded for #34 but released in specification 0.14.11, the release of #250 (the release of #34 is 0.16.1 and carries no item).
 
```
