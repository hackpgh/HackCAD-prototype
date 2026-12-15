---
id: R-TYPE-002.CR-3
target: R-TYPE-002
kind: correction
version: 0.8.6
date: 2026-12-15
issue: 161
summary: "as built (#161): TC-2 does not judge the time in the simulator"
from: 0be6c850ed91
to: c91de5854e6f
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -10,2 +10,2 @@
 **When** the profiles are loaded.
-**Then** all built-in types are unchanged; three reports name the file, with `units` and `script` named for the first and last; and the second run returns the built-in types within 2.5 s.
+**Then** all built-in types are unchanged; three reports name the file, with `units` and `script` named for the first and last; and the second run returns the built-in types within 2.5 s. In the iPadOS simulator that time is printed and not judged.
```
