---
id: R-APP-028.CR-2
target: R-APP-028
kind: clarification
version: 0.19.2
date: 2026-12-19
issue: "#264"
summary: "as built (#264): the Name field of Properties is built; a part is selected when its row alone is chosen in the tree, no field while a tool is on, a refused name left keeps its reason"
from: e113a2b2fbdc
to: c860cc46168d
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built (#269).** The shell compares the field with the old name and sends no command when they are the same, so no empty undo step is made; the commands themselves still accept the same name. The Name field of R-APP-029 named in C8 is not built yet.
+**As built (#269).** The shell compares the field with the old name and sends no command when they are the same, so no empty undo step is made; the commands themselves still accept the same name. The Name field of R-APP-029 named in C8 is built by #264 and renames with the same command and reasons.
```
