---
id: A-DOC-1.CR-5
target: A-DOC-1
kind: correction
version: 0.10.30
date: 2026-12-17
issue: "#226"
summary: "as built (#226): each module declares in its own tables which commands and views need the bodies and which views are read apart; hc_api.cpp and modules.cpp keep no lists"
from: a396169dffd4
to: d977787dba44
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** The document is `src/core/document.*`. Each module of the core offers its commands as a table `commands()`: `project_commands.cpp` (parts, planes, names, type and units), `features/extrude_commands.cpp`, `attach/`, `sketch/` and `params/`; `src/core/modules.cpp` lists the modules, one line each, and the registry is joined from their tables, refusing a name two modules both use (#186). A new feature adds its own module and its line there, and no longer edits a central list of commands; a command that refuses leaves nothing behind, and a command can carry `remove` or `measure` to settle a clash of a sketch in the same step (R-SKT-024). Names of faces and edges are stored with each reference as the name and a fingerprint, and a repair command replaces or confirms them in one undo step (R-HIST-006). The commands of these modules read their arguments with one set of helpers, `src/core/sketch/args.h`, and the sketch commands that take formulas share one opening that works them out (#180).
+**As built.** The document is `src/core/document.*`. Each module of the core offers its commands as a table `commands()`: `project_commands.cpp` (parts, planes, names, type and units), `features/extrude_commands.cpp`, `attach/`, `sketch/` and `params/`; `src/core/modules.cpp` lists the modules, one line each, and the registry is joined from their tables, refusing a name two modules both use (#186). A command that reads the bodies says so in the same table, beside its function (#226; A-API-1). A new feature adds its own module and its line there, and no longer edits a central list of commands; a command that refuses leaves nothing behind, and a command can carry `remove` or `measure` to settle a clash of a sketch in the same step (R-SKT-024). Names of faces and edges are stored with each reference as the name and a fingerprint, and a repair command replaces or confirms them in one undo step (R-HIST-006). The commands of these modules read their arguments with one set of helpers, `src/core/sketch/args.h`, and the sketch commands that take formulas share one opening that works them out (#180).
```
