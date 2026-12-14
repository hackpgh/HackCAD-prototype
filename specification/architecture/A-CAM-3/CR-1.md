---
id: A-CAM-3.CR-1
target: A-CAM-3
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: e7d4d622e30f
to: ace2f194277a
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,2 @@
 
-Tool changes follow the machine profile. A machine that changes tools inside a job gets one file per setup (per side, for a board) with the changes inside it; a machine that cannot gets one file per tool. The Genmitsu changes tools mid-job: its controller re-measures Z with a bitsetter after each change, so the post writes the change and never a Z offset of its own (SRC-31). The exact command that controller expects is still open and is a setting in its dialect template.
+Tool changes follow the machine profile. A machine that changes tools inside a job gets one file per setup (per side, for a board) with the changes inside it; a machine that cannot gets one file per tool. The post never writes a Z offset of its own across a change. The commands for a change are data in the machine's dialect template.
```
