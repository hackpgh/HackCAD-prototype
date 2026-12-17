---
id: A-DOC-1.CR-3
target: A-DOC-1
kind: editorial
version: 0.10.17
date: 2026-12-16
issue: "#180"
summary: "as built (#180): the commands and views of sketches share their argument helpers and their opening"
from: d95b31c3a5d9
to: 95c68a0a4de2
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** The document is `src/core/document.*` with the commands of `src/core/commands.cpp`, of `params/`, of `sketch/` and of `attach/`, each module offering a table `commands()` to the registry; a command that refuses leaves nothing behind, and a command can carry `remove` or `measure` to settle a clash of a sketch in the same step (R-SKT-024). Names of faces and edges are stored with each reference as the name and a fingerprint, and a repair command replaces or confirms them in one undo step (R-HIST-006).
+**As built.** The document is `src/core/document.*` with the commands of `src/core/commands.cpp`, of `params/`, of `sketch/` and of `attach/`, each module offering a table `commands()` to the registry; a command that refuses leaves nothing behind, and a command can carry `remove` or `measure` to settle a clash of a sketch in the same step (R-SKT-024). Names of faces and edges are stored with each reference as the name and a fingerprint, and a repair command replaces or confirms them in one undo step (R-HIST-006). The commands of these modules read their arguments with one set of helpers, `src/core/sketch/args.h`, and the sketch commands that take formulas share one opening that works them out (#180).
```
