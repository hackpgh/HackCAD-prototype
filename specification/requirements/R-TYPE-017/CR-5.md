---
id: R-TYPE-017.CR-5
target: R-TYPE-017
kind: revision
version: pending
date: 2026-12-27
issue: "#77"
summary: "as built (#77): Woodworking has the tools Panel from boards, Cabinet and Drawers"
from: 0d01c185f152
to: 29c044c8961a
---

## Clauses

@ C2 edit
~ A-PROF-1 MUST list in each built-in type profile only its own tools: woodworking `cut_from_stock`, {+`glue_up`, +}`joinery`,{+ `cabinet`, `drawers`,+} `arrange`, `exploded_view`, `text`; print3d `split`, `shell`, `draft`, `fits`, `colour`, `orient`, `text`; electronics `board`, `place_part`, `route`, `enclosure`, `design_check`; machining `hole_wizard`, `thread`, `pocket`, `chamfer`, `tolerance`.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -12,2 +12,2 @@
 
-**Then** Parameters, then Text, Exploded view, Arrange, Joinery and Cut from stock move into "More ▾" before any common tool does; only when all of them are there does Measure follow, then Combine.
+**Then** Parameters, then Text, Exploded view, Arrange, Drawers, Cabinet, Joinery, Panel from boards and Cut from stock move into "More ▾" before any common tool does; only when all of them are there does Measure follow, then Combine.
```
