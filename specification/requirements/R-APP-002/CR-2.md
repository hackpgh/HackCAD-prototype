---
id: R-APP-002.CR-2
target: R-APP-002
kind: correction
version: 0.4.5
date: 2026-12-14
issue: "#8"
summary: "as built (#8): the shortcuts are also tested in another workspace"
from: c9eafb701239
to: 28f6d75eb1b7
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -12,2 +12,2 @@
 
-Not covered yet: the same in another workspace, because there are no workspace tabs.
+Then the tab Drawing is opened, and undo and redo are pressed once more: they do the same there.
```
