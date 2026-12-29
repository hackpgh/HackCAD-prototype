---
id: R-ELEC-011.CR-1
target: R-ELEC-011
kind: correction
version: pending
date: 2026-12-28
issue: 116
summary: "as built (#116): the common form is made of drawn and typed boards for now"
from: 66d9541cdaa6
to: 593e8c208bfc
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,5 +2,5 @@
 
-This works the same for every kind of board: drawn here, linked from KiCad, a proto board, or a reference board described by measurements. All of them are first put in one common form (outline, thickness, holes, components with height, ports and whether they run warm). Enclosures use that same form.
+This works the same for every kind of board: drawn here, linked from KiCad, a proto board, or a reference board described by measurements. All of them are first put in one common form (outline, thickness, holes, components with height, ports and whether they run warm). Enclosures use that same form. For now it is made of a board that is drawn here and of one that is typed by its size and mounting holes; proto boards and boards from KiCad join when they are built.
 
-A component uses its library model, or a box of its size. If its height is not known, it becomes a flat 1 mm box and is listed so that the member can type the height. After the board is edited, its solid follows, and joints, sketches and openings on its holes and ports stay attached.
+A component uses its library model, or a box of its size. If its height is not known, it becomes a flat box of 1 mm and is listed so that the member can type the height. After the board is edited, its solid follows, and joints, sketches and openings on its holes and ports stay attached.
 
```
