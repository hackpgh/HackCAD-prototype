---
id: F-CAM-8.CR-1
target: F-CAM-8
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: 2975dec82cf3
to: 324a65fcbd85
---

## Clauses

@ AC2 edit
~ The double-sided handheld board gives two setups with registration pins that simulate with 0 warnings and post one file per side on [-the-]{+a+} [-Genmitsu-]{+machine+} [-once its-]{+whose+} profile is [-complete-]{+Ready and that can change tools during a job+} (SRC-19#p25, step [-22; SRC-31)-]{+22)+} (UC-2).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -16,3 +16,3 @@
 - The night-light board gives four operations in this order: isolation, 0.9 mm drills, 1.0 mm drills, outline (SRC-21#p14, step 12) (UC-1).
-- The double-sided handheld board gives two setups with registration pins that simulate with 0 warnings and post one file per side on the Genmitsu once its profile is complete (SRC-19#p25, step 22; SRC-31) (UC-2).
+- The double-sided handheld board gives two setups with registration pins that simulate with 0 warnings and post one file per side on a machine whose profile is Ready and that can change tools during a job (SRC-19#p25, step 22) (UC-2).
 - A gap narrower than the bit's cut is marked on the board with both widths, and a finer bit is offered (UC-1).
```
