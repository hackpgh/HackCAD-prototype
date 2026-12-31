---
id: R-ASM-008.CR-2
target: R-ASM-008
kind: correction
version: pending
date: 2026-12-30
issue: 104
summary: "as built (#104): Space moves no part while the Explode panel is closed; it repeats no tool, as there is no such key outside the sketch"
from: 05530fc3f719
to: 410b7435ca40
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -12,2 +12,2 @@
 
-**Then** the first plays or reverses the explosion, and the second repeats the last tool.
+**Then** the first plays or reverses the explosion, and the second moves no part.
```
