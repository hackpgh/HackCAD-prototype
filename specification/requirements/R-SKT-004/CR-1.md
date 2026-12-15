---
id: R-SKT-004.CR-1
target: R-SKT-004
kind: correction
version: 0.8.0
date: 2026-12-15
issue: "#13"
summary: "as built (#13): the benchmark comparison is a Python build test, build.benchmarks; the timing test is skipped in sanitizer and unoptimised builds"
from: 3aa9e6d1b64b
to: ebbe3a467ede
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** the 95th percentile of the step time is under 16 ms on the CI reference runner.
+
+In a build with sanitizers or without optimisation the times are printed and the test is skipped, since such times say nothing about the budget.
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,3 +6,3 @@
 
-Framework: GoogleTest.
+Framework: Python unittest, as the build test `build.benchmarks`.
 
```
