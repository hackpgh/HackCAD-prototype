---
id: R-TYPE-006.CR-1
target: R-TYPE-006
kind: correction
version: 0.4.5
date: 2026-12-14
issue: "#8"
summary: "as built (#8): the tools in the order and with the names of the project type"
from: 0ce53488acd9
to: cb9d41cd01d9
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -10,2 +10,2 @@
 **When** nothing, then the top face, then an edge is selected.
-**Then** the starting tools show first; the face shows Sketch, Push-pull, Fillet and Hole, not the test tool; the edge shows Fillet and the test tool, not Sketch; and command search gives the test tool the line "Select an edge first" while the face is selected.
+**Then** the starting tools show first; the face shows Sketch, Push-pull, Hole, and Fillet and chamfer in this order of the project type, not the test tool; the edge shows Fillet and chamfer and the test tool, not Sketch; and while the face is selected, the test tool is disabled and gives "Select an edge first" as the reason, in its tooltip and to every other place that lists tools.
```
