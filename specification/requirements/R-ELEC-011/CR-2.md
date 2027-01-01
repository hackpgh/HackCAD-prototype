---
id: R-ELEC-011.CR-2
target: R-ELEC-011
kind: revision
version: pending
date: 2026-12-31
issue: "#117"
summary: "as built (#117): KiCad 9 and 10; what is not taken over is named; when a reload starts and waits; what a copy leaves out; Link a KiCad file works; the link is kept with the board"
from: 593e8c208bfc
to: cd6a2fd36886
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-This works the same for every kind of board: drawn here, linked from KiCad, a proto board, or a reference board described by measurements. All of them are first put in one common form (outline, thickness, holes, components with height, ports and whether they run warm). Enclosures use that same form. For now it is made of a board that is drawn here and of one that is typed by its size and mounting holes; proto boards and boards from KiCad join when they are built.
+This works the same for every kind of board: drawn here, linked from KiCad, a proto board, or a reference board described by measurements. All of them are first put in one common form (outline, thickness, holes, components with height, ports and whether they run warm). Enclosures use that same form. It is made of a board that is drawn here, of one that is linked from KiCad and of one that is typed by its size and mounting holes; proto boards are still to come.
 
```
