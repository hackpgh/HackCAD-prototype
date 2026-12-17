---
id: A-DOC-1.CR-4
target: A-DOC-1
kind: correction
version: 0.10.18
date: 2026-12-16
issue: "#186"
summary: "as built (#186): each core module offers its commands and views as tables, joined from the list of modules in src/core/modules.cpp"
from: 95c68a0a4de2
to: a396169dffd4
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** The document is `src/core/document.*` with the commands of `src/core/commands.cpp`, of `params/`, of `sketch/` and of `attach/`, each module offering a table `commands()` to the registry; a command that refuses leaves nothing behind, and a command can carry `remove` or `measure` to settle a clash of a sketch in the same step (R-SKT-024). Names of faces and edges are stored with each reference as the name and a fingerprint, and a repair command replaces or confirms them in one undo step (R-HIST-006). The commands of these modules read their arguments with one set of helpers, `src/core/sketch/args.h`, and the sketch commands that take formulas share one opening that works them out (#180).
+**As built.** The document is `src/core/document.*`. Each module of the core offers its commands as a table `commands()`: `project_commands.cpp` (parts, planes, names, type and units), `features/extrude_commands.cpp`, `attach/`, `sketch/` and `params/`; `src/core/modules.cpp` lists the modules, one line each, and the registry is joined from their tables, refusing a name two modules both use (#186). A new feature adds its own module and its line there, and no longer edits a central list of commands; a command that refuses leaves nothing behind, and a command can carry `remove` or `measure` to settle a clash of a sketch in the same step (R-SKT-024). Names of faces and edges are stored with each reference as the name and a fingerprint, and a repair command replaces or confirms them in one undo step (R-HIST-006). The commands of these modules read their arguments with one set of helpers, `src/core/sketch/args.h`, and the sketch commands that take formulas share one opening that works them out (#180).
```
