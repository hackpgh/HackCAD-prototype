---
id: R-PRM-003.CR-3
target: R-PRM-003
kind: correction
version: 0.8.6
date: 2026-12-15
issue: 161
summary: "as built (#161): TC-5 does not judge times in the simulator"
from: af08d4fd946b
to: 84142fa16019
---

## Clauses

(none)

## Files

```diff
--- a/TC-5.md
+++ b/TC-5.md
@@ -12,2 +12,2 @@
 
-**Then** the 95th percentile of the evaluation time is under 5 ms on the CI reference runner. Because a busy computer holds up programs too, the 100 changes are one batch, the test runs up to 5 batches and stops at the first whose 95th percentile is under 5 ms, and the best batch is judged; every batch's median and 95th percentile is printed. An evaluation slowed on purpose by 6 ms has to fail in each of 3 batches.
+**Then** the 95th percentile of the evaluation time is under 5 ms on the CI reference runner. Because a busy computer holds up programs too, the 100 changes are one batch, the test runs up to 5 batches and stops at the first whose 95th percentile is under 5 ms, and the best batch is judged; every batch's median and 95th percentile is printed. An evaluation slowed on purpose by 6 ms has to fail in each of 3 batches. In the iPadOS simulator the times are printed and not judged.
```
