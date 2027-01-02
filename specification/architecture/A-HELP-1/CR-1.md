---
id: A-HELP-1.CR-1
target: A-HELP-1
kind: revision
version: pending
date: 2027-01-01
issue: 140
summary: "As built (#140): the step lists and the counting are in the shell, as one table, and the coach is in the core"
from: 37216d88d95d
to: 53600f2bcf9c
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,2 @@
 
-It sits in the core because all its answers depend on model state; the shell only displays them.
+**As built (#9, #140).** The component is in two places. What failed and how to mend it is worked out in the core, because that depends on the model. What a tool still needs depends on what the member has picked and typed before anything is in the model, so the step lists, the counting of uses and the choice between the full and the short hint are in the shell. The steps, the short forms and the end of each tool are one table with translatable texts; each mode answers only whether a pick that a step names is there. The full hints are translatable too, but are still written beside the tool that shows them. The tutorials are not built yet.
```
