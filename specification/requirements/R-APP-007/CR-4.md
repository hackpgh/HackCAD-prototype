---
id: R-APP-007.CR-4
target: R-APP-007
kind: clarification
version: 0.10.28
date: 2026-12-17
issue: "#221"
summary: "as built (#221): audit of the clean-ups #179-#189, #177, #191, #217 and the known gaps #218-#220"
from: c3035f272a76
to: 4e91b7194649
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,4 @@
 
+**Known gap (#218).** While a large recovery copy goes to the disk, the system sometimes holds up the journal line of a change on the window's thread for 25 to 39 ms (6 of 60 first runs in an optimised build on Apple silicon); the app holds no lock of its own while the copy is written, so C3 is not met on every computer and the fix waits for the developer.
+
 **Rationale.** Autosave must protect work without making decisions for the member or interrupting a drag (AP-1).
```
