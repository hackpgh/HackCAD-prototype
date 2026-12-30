---
id: R-ELEC-004.CR-2
target: R-ELEC-004
kind: correction
version: pending
date: 2026-12-30
issue: "#127"
summary: "As built: a wire on the underside may end at a pad with a leg but not at a cut, a trail of solder adds the bridges that are missing, and a connection that a wire adds to the circuit is named with an Undo button; a Nano fits a stripboard once its strips are cut (#127)"
from: abf55eab44d4
to: 555516a3fb86
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -17,3 +17,3 @@
 
-Three limits are known. Holes under the body of a part are not blocked, only the holes its legs use. A part that joins two nets by standing in one column with another part is not refused: pointing at the hole shows both nets. On a stripboard a part with two rows of legs across the same strips, such as the Nano, counts as shorted, because strips cannot be cut in the app yet (#127). The shortest and longest lead spans of the resistor, the LED and the photoresistor are our own judgement.
+Three limits are known. Holes under the body of a part are not blocked, only the holes its legs use. A part that joins two nets by standing in one column with another part is not refused: the board marks it as an extra connection and the panel names both nets. On a stripboard a part with two rows of legs across the same strips, such as the Nano, counts as shorted until each of those strips is cut between the rows with **Cut strip**. The shortest and longest lead spans of the resistor, the LED and the photoresistor are our own judgement.
 
```
