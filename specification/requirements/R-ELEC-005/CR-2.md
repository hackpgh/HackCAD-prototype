---
id: R-ELEC-005.CR-2
target: R-ELEC-005
kind: correction
version: pending
date: 2026-12-30
issue: "#127"
summary: "As built: a wire on the underside may end at a pad with a leg but not at a cut, a trail of solder adds the bridges that are missing, and a connection that a wire adds to the circuit is named with an Undo button; a Nano fits a stripboard once its strips are cut (#127)"
from: ecb001cd8be2
to: dfb1cda6487f
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 
-On a stripboard and a perfboard the words are "Strip c, columns 1–24" and "Hole c4". The holes of a rail are counted along the rail, so "−16" is the sixteenth hole and not column 16. Cuts, bridges and wires that a project file holds are counted; the app cannot draw or make them yet (#127).
+On a stripboard and a perfboard the words are "Strip c, columns 1–24" and "Hole c4". The holes of a rail are counted along the rail, so "−16" is the sixteenth hole and not column 16. Cuts, bridges and wires are counted, whether drawn in the app or held by a project file.
 
```
