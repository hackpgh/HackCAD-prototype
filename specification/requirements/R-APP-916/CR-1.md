---
id: R-APP-916.CR-1
target: R-APP-916
kind: correction
version: 0.6.0
date: 2026-12-14
issue: 149
summary: "as built (#149): the project view also gives the type in use and the precision; each view has query:/view: entries in the schema, so a new view keeps the schema version"
from: 22f162a83818
to: d44a1a7e3f8c
---

## Clauses

@ C2 edit
~ A-API-1 MUST offer the views `project` (name, type, [-units-]{+the type in use, units, precision+} and tool sets) and `outline` (the parts and the features of each), each with the content that `hc_get_project` and `hc_get_outline` give

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Anything that has to look at the model without changing it asks the core with one function, `hc_query`, and gets JSON back. The first two views are `project` (name, type, units, tool sets) and `outline` (parts and their features), which carry what the shell already reads with `hc_get_project` and `hc_get_outline`. A read never makes a log entry, an event or a new revision. An unknown view or bad arguments give an error with a reason. The other views that A-API-1 lists (history, parameters, constraints, warnings, tables, toolpaths, measurements) arrive with the features that need them, and each takes its place beside the first two.
+**Requirement.** Anything that has to look at the model without changing it asks the core with one function, `hc_query`, and gets JSON back. The first two views are `project` (name, type, the type in use, units, precision, tool sets) and `outline` (parts and their features), which carry what the shell already reads with `hc_get_project` and `hc_get_outline`. A read never makes a log entry, an event or a new revision. An unknown view or bad arguments give an error with a reason. Each view's arguments and its answer have their own entries in the published schema (`query:<view>` and `view:<view>`), so a new view does not change the schema version. The other views that A-API-1 lists (history, parameters, constraints, warnings, tables, toolpaths, measurements) arrive with the features that need them, and each takes its place beside the first two.
 
```
