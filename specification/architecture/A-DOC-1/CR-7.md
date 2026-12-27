---
id: A-DOC-1.CR-7
target: A-DOC-1
kind: clarification
version: pending
date: 2026-12-27
issue: "#372"
summary: "as built (#372): the view history plans the model once per read, and the shell reads it once per change (Project::history); what it gives is unchanged"
from: 4f225e4a1fe8
to: 7a91b7d39e0f
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** The document is `src/core/document.*`. Each module of the core offers its commands as a table `commands()`: `project_commands.cpp` (parts, planes, names, type and units), `features/extrude_commands.cpp`, `attach/`, `sketch/` and `params/`; `src/core/modules.cpp` lists the modules, one line each, and the registry is joined from their tables, refusing a name two modules both use (#186). A command that reads the bodies says so in the same table, beside its function (#226; A-API-1). A new feature adds its own module and its line there, and no longer edits a central list of commands; a command that refuses leaves nothing behind, and a command can carry `remove` or `measure` to settle a clash of a sketch in the same step (R-SKT-024). Names of faces and edges are stored with each reference as the name and a fingerprint, and a repair command replaces or confirms them in one undo step (R-HIST-006). The commands of these modules read their arguments with one set of helpers, `src/core/sketch/args.h`, and the sketch commands that take formulas share one opening that works them out (#180).
+**As built.** The document is `src/core/document.*`. Each module of the core offers its commands as a table `commands()`: `project_commands.cpp` (parts, planes, names, type and units), `features/extrude_commands.cpp`, `attach/`, `sketch/` and `params/`; `src/core/modules.cpp` lists the modules, one line each, and the registry is joined from their tables, refusing a name two modules both use (#186). A command that reads the bodies says so in the same table, beside its function (#226; A-API-1). A new feature adds its own module and its line there, and no longer edits a central list of commands; a command that refuses leaves nothing behind, and a command can carry `remove` or `measure` to settle a clash of a sketch in the same step (R-SKT-024). Names of faces and edges are stored with each reference as the name and a fingerprint, and a repair command replaces or confirms them in one undo step (R-HIST-006). The commands of these modules read their arguments with one set of helpers, `src/core/sketch/args.h`, and the sketch commands that take formulas share one opening that works them out (#180). The view `history` (`src/core/history/views.cpp`) takes one snapshot and makes the plan of the model once for all its parts, not once for each (#372).
```
