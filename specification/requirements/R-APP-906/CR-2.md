---
id: R-APP-906.CR-2
target: R-APP-906
kind: correction
version: 0.6.1
date: 2026-12-14
issue: "#10"
summary: "as built (#10): the stuck-step test shortens the wait and checks the 30 s default; Create's action is disconnected in a test, not a separate build"
from: 7572b74e3a28
to: 1a7c57a2025a
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,4 +6,4 @@
 
-**Given** a test build in which Create does nothing, and another in which the rebuild-finished event is never sent.
+**Given** a test in which Create's action is disconnected, and one in which no rebuild happens after Create (Qt Test of the harness; the wait limit is shortened for the second, and the default of 30 s is checked).
 **When** `acceptance.S7.01` runs on the first and a step that waits for a rebuild runs on the second.
-**Then** the first fails with `S7 step 1`, the object name of the control, expected `Model workspace` and actual `Start screen`; the second fails after 30 s naming the event it waited for.
+**Then** the first fails with `S7 step 1`, the object name of the control, expected `Model workspace` and actual `Start screen`; the second fails after the limit, naming the event it waited for, the control after which it waited and the seconds it waited.
```
