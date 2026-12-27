---
id: R-TYPE-017.CR-6
target: R-TYPE-017
kind: correction
version: pending
date: 2026-12-27
issue: "#78"
summary: "as built (#78): the test fit runs after each change of a project with joints and tells what a new joint leaves open; gaps up to 2 in; panels of a cabinet are refused; the build order leaves out references and screws of joints; the tool is called Test fit"
from: 29c044c8961a
to: 38c8ffbfd1a1
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -12,2 +12,2 @@
 
-**Then** Parameters, then Text, Exploded view, Arrange, Drawers, Cabinet, Joinery, Panel from boards and Cut from stock move into "More ▾" before any common tool does; only when all of them are there does Measure follow, then Combine.
+**Then** Parameters, then Text, Test fit, Arrange, Drawers, Cabinet, Joinery, Panel from boards and Cut from stock move into "More ▾" before any common tool does; only when all of them are there does Measure follow, then Combine.
```
