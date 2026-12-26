---
id: M-PRM-2.CR-1
target: M-PRM-2
kind: correction
version: 0.21.1
date: 2026-12-25
issue: 354
summary: Only the table of variants is stored; sets travel as text (#354)
from: 7b2bc2881ee5
to: bd1ed6ace6c6
---

## Clauses

@ F4 edit
~ columns: [-list<string>-]{+list<ParameterID>+} — [-parameter-]{+the+} [-names-]{+parameters+} the table [-controls-]{+varies; a project has at most one table+}
@ F5 edit
~ rows: list<Row> — {+each with an id, +}a [-name-]{+name, a quantity of 0 or more+} and one [-expression-]{+formula+} per [-column-]{+varied parameter+}
@ R1 edit
~ parameters: → M-PRM-1 [-(1..*)-]{+(0..*)+} — the parameters it sets
@ F1 delete
- id: string · key — for example variants-1
@ F2 delete
- kind: enum — set or variants
@ F3 delete
- name: string — for example Bin sizes
@ F6 delete
- activeRow: string · optional — the variant shown in the model
@ F7 delete
- namePattern: string · optional — export file name with parameter names in braces

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
-A group of parameter values handled together. As a set it can be copied between projects, such as a Gridfinity set with `grid = 42`. As a variant table it lists several versions of one design, one row each, for switching and batch export (SRC-15#p17, SRC-15#p29).
+The versions of one design, one row each, for switching and batch export (SRC-15#p17, SRC-15#p29). The row the model shows is the one whose values it has at present, so no active row is stored.
+
+A set of parameters that goes from one project to another, such as a Gridfinity set with `grid = 42`, travels as text (R-PRM-011) and becomes ordinary parameters in a group; the project stores no set.
```
