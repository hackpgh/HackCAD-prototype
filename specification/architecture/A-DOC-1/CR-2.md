---
id: A-DOC-1.CR-2
target: A-DOC-1
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 5470b797d6ae
to: d95b31c3a5d9
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 Readers get an immutable snapshot of the document at a revision. That is what lets the evaluator work on another thread while the user keeps editing. The modules (woodworking, electronics, CAM and so on) register their own commands here, which is how every tool stays available in every project type (SRC-15#p45).
+
+**As built.** The document is `src/core/document.*` with the commands of `src/core/commands.cpp`, of `params/`, of `sketch/` and of `attach/`, each module offering a table `commands()` to the registry; a command that refuses leaves nothing behind, and a command can carry `remove` or `measure` to settle a clash of a sketch in the same step (R-SKT-024). Names of faces and edges are stored with each reference as the name and a fingerprint, and a repair command replaces or confirms them in one undo step (R-HIST-006).
```
