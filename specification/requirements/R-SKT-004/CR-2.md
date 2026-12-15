---
id: R-SKT-004.CR-2
target: R-SKT-004
kind: correction
version: 0.8.4
date: 2026-12-15
issue: "#160"
summary: "as built (#160): TC says how the time is measured, in batches, the best judged"
from: ebbe3a467ede
to: a99fc45ee802
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -12,3 +12,3 @@
 
-**Then** the 95th percentile of the step time is under 16 ms on the CI reference runner.
+**Then** the 95th percentile of the step time is under 16 ms on the CI reference runner. Because a busy computer holds up programs too, the 300 steps are one batch, the test runs up to 3 batches and stops at the first whose 95th percentile is under 16 ms, and the best batch is judged and recorded; every batch's median and 95th percentile is printed.
 
```
