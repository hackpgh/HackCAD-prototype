---
id: R-HIST-002.CR-2
target: R-HIST-002
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: dcbcc6625c5b
to: 59e308944e76
---

## Clauses

@ meta.source
- [F-HIST-1.AC6, F-HIST-5.AC2, F-HIST-2.AC7]
+ [F-HIST-1.AC6, F-HIST-5.AC2, F-HIST-5.AC6, F-HIST-5.AC7, F-HIST-2.AC7]

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,4 @@
 
+**While a sketch is dragged** (as built, #27). Each move of the pointer is one `drag_sketch` command, which is solved at once, so the sketch follows the pointer at every frame. If a step uses the sketch, the command starts a job and the next move stops it before its next step; nothing waits for the pointer to be let go, and no outdated result is shown. The model of the shell does not change meanwhile, and the window answers all the time. Waiting 150 ms for a pause, and rebuilding only when the pointer is let go when a part is heavy, are R-HIST-016 and R-HIST-017, which are not built.
+
 **Rationale.** Dragging produces many edits a second. Only the last one matters, and showing half-finished results would look like a broken model (SRC-15#p42, SRC-15#p45).
```
