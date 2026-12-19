---
id: R-SKT-004.CR-4
target: R-SKT-004
kind: correction
version: 0.17.1
date: 2026-12-19
issue: "#39"
summary: "as built (#39): benchmarks compared with the version before on one runner, in two runs, budgets scaled to the runner"
from: 2f9a2c3d3dac
to: 004ddcc70c57
---

## Clauses

@ C2 edit
~ A-BLD-1 MUST fail the build when the sketch benchmark's median is more than 10% slower than [-its-]{+that+} [-recorded-]{+of+} [-baseline.-]{+the version before, as R-APP-909.C3 states.+}
@ V1 edit
~ The benchmark prints its median and 95th percentile and compares them with the [-budget-]{+budget;+} [-and-]{+CI compares+} the [-baseline.-]{+median with the version before.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,5 +8,5 @@
 
-**Given** a baseline file with a median of 8.0 ms.
+**Given** the results of the version before with a median of 8.0 ms.
 
-**When** the comparison script reads a run with a median of 8.9 ms, and then one with 8.7 ms.
+**When** `tools/benchmarks.py compare` reads a run of the new version with a median of 8.9 ms, and then one with 8.7 ms.
 
--- a/prose.md
+++ b/prose.md
@@ -4,6 +4,6 @@
 
-**Verification.** The benchmark prints its median and 95th percentile and compares them with the budget and the baseline.
+**Verification.** The benchmark prints its median and 95th percentile and compares them with the budget; CI compares the median with that of the version before on the same machine (R-APP-909).
 
 - TC-1 (GoogleTest): Solve time for 200 entities.
-- TC-2 (GoogleTest): A slower solver fails CI.
+- TC-2 (Python unittest): A slower solver fails CI.
 - TC-M1 (manual): Dragging feels immediate on the floor hardware.
```
