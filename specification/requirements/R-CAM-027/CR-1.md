---
id: R-CAM-027.CR-1
target: R-CAM-027
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96): the whole job is posted from the moves that were simulated, further reasons to refuse, two kinds of controller with only commands they know, a tap only with a reversing spindle, and what is not confirmed about a stop"
from: d47ae3aa8b7a
to: d50eb6b157cc
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,3 +6,3 @@
 
-**Runner.** GoogleTest (core)
+**Runner.** Qt Test (shell)
 
--- a/prose.md
+++ b/prose.md
@@ -13,2 +13,4 @@
 
+**As built.** The confirmation is kept in the settings of the member on this computer. The check box for it is there only after dry-run files were saved for the machine as it is now, and it asks for a run that the member watched. An answer to the question counts only while the dialog is open.
+
 **Verification.** GoogleTest checks heights and commands with the separate interpreter. Qt Test checks the defaults and the keys. The manual test watches a run over a blank. The lowest point of a dry run's path is 10 mm above the blank, and no command starts the spindle.
```
