---
id: R-APP-028.CR-1
target: R-APP-028
kind: correction
version: 0.19.1
date: 2026-12-19
issue: "#269"
summary: "as built (#269): the shell sends no command when the name is the same (C7); the R-APP-029 Name field of C8 is not built yet"
from: c9e69e68d8a8
to: e113a2b2fbdc
---

## Clauses

@ C7 edit
~ A-DOC-1 MUST rename with the commands rename_part and rename_feature as one undo step, keep the name without the spaces at its ends, and [-change-]{+send+} [-nothing-]{+no command+} when the name {+in the field +}is the [-same.-]{+same as before.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** Qt Test on the model tree and the Sketches tab with simulated double-clicks and keys, reading the names in each place.
+
+**As built (#269).** The shell compares the field with the old name and sends no command when they are the same, so no empty undo step is made; the commands themselves still accept the same name. The Name field of R-APP-029 named in C8 is not built yet.
```
