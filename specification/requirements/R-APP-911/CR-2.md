---
id: R-APP-911.CR-2
target: R-APP-911
kind: correction
version: pending
date: 2026-12-22
issue: "#141"
summary: "as built (#141): HackCAD --measure-startup, and the benchmark names of the floor run"
from: b53115894b79
to: 08e4582ec122
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-**Given** a built app on a CI machine (Qt Test `measure_test`).
+**Given** a built app on a CI machine (Qt Test `self_measure_test`).
 **When** it is started with `--measure-startup`.
```
