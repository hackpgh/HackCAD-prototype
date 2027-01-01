---
id: R-ELEC-024.CR-2
target: R-ELEC-024
kind: correction
version: pending
date: 2027-01-01
issue: "#122"
summary: Enclosure is built (#122) and takes it
from: d875c080a7dc
to: dd93dbb88570
---

## Clauses

@ C6 edit
~ A-EVAL-1 MUST give the plate the fabrication process print and describe it in the common form of a board, with the ports and warm parts of all its modules, so that Enclosure can take [-it (#122 builds Enclosure).-]{+it.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 
-Moving a module later moves its standoffs, and a fitted plate grows with it. The plate has the print chip, and is described like a board, so that Enclosure can accept it once that is built (#122). A plate works with modules that are placed in the model; a module that hangs on a joint is refused.
+Moving a module later moves its standoffs, and a fitted plate grows with it. The plate has the print chip, and is described like a board, so that Enclosure accepts it. A plate works with modules that are placed in the model; a module that hangs on a joint is refused.
 
```
