---
id: R-ELEC-005.CR-3
target: R-ELEC-005
kind: clarification
version: pending
date: 2027-01-02
issue: 133
summary: "As built (#133): the words for a hole on one of several breadboards"
from: dfb1cda6487f
to: 12d2bd12b831
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 
-On a stripboard and a perfboard the words are "Strip c, columns 1–24" and "Hole c4". The holes of a rail are counted along the rail, so "−16" is the sixteenth hole and not column 16. Cuts, bridges and wires are counted, whether drawn in the app or held by a project file.
+On a stripboard and a perfboard the words are "Strip c, columns 1–24" and "Hole c4". The holes of a rail are counted along the rail, so "−16" is the sixteenth hole and not column 16. On a layout of several breadboards the words end with the number of the board, such as "of board 2". Cuts, bridges and wires are counted, whether drawn in the app or held by a project file.
 
```
