---
id: R-CAM-001.CR-3
target: R-CAM-001
kind: editorial
version: 0.21.4
date: 2026-12-30
issue: 402
summary: "audit (#402): test case for keeping the last setup"
from: 398321bd3725
to: 54a647e58920
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: The last setup stays
+verifies: [C9]
+---
+
+**Runner.** GoogleTest (core), tests/core/cam/job_test.cpp.
+
+**Given** a job with one setup.
+
+**When** that setup is deleted.
+
+**Then** it is refused with "A job needs at least one setup. Delete the job instead."
```
