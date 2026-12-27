---
id: R-ASM-008.CR-1
target: R-ASM-008
kind: clarification
version: 0.21.3
date: 2026-12-27
issue: "#371"
summary: "specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses"
from: 15ce7489cbaa
to: 05530fc3f719
---

## Clauses

@ C6 edit
~ A-UI-1 MUST let Space [-switch-]{+play+} [-between-]{+the+} [-assembled-]{+explosion,+} [-and-]{+or+} [-exploded-]{+reverse it,+} while the Explode panel is open, and only then.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -12,2 +12,2 @@
 
-**Then** the first switches the view, and the second repeats the last tool.
+**Then** the first plays or reverses the explosion, and the second repeats the last tool.
--- a/prose.md
+++ b/prose.md
@@ -5,3 +5,3 @@
 - The assembly solver must not change any position, joint or study, and must return every part exactly to its place at 0%.
-- The app window must let Space switch between assembled and exploded while the Explode panel is open, and only then.
+- The app window must let Space play or reverse the explosion while the Explode panel is open, and only then.
 - The assembly solver must keep a sub-assembly together as one step unless it is opened.
```
