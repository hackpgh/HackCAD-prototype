---
id: R-ELEC-031.CR-1
target: R-ELEC-031
kind: correction
version: pending
date: 2026-12-30
issue: "#120"
summary: "As built: the wiring list and the pin map as views of the circuit, where the lengths and the abilities come from, lists of pins that fit in place of a click on the board, the limits of a pasted list, and what the circuit keeps of a loose wire and a name in code (#120)"
from: 0b46309b23bb
to: 5c0d9b1b66c8
---

## Clauses

@ C3 edit
~ A-ELEC-1 MUST measure a wire along its route: from pin to pin along the faces of the body between them when they share one, or otherwise straight, plus 20 mm at each [-end.-]{+end; a part that is not placed in the model gives no length until one is typed.+}
@ C4 edit
~ A-ELEC-1 MUST take the longest distance over the full travel when a joint moves one [-end.-]{+end, and name a joint that slides without a limit, which the length cannot reckon with.+}
@ C6 edit
~ A-ASM-1 MUST list wires in the BOM by net colour with each length raised by 10% and rounded up to the next 10 [-mm.-]{+mm, and write them to `wiring-list.csv` in the export by process.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,5 +2,5 @@
 
-The length follows the route: along the faces of the body that both pins share, or straight, with 20 mm extra at each end for the connection. If one end moves, the longest distance over the whole travel counts. A member can type a length instead. The parts list adds 10% spare and rounds up to the next 10 mm: 420 mm is listed as 470 mm to cut.
+The length follows the route: along the faces of the body that both pins share, or straight, with 20 mm extra at each end for the connection. If one end moves, the longest distance over the whole travel counts. A member can type a length instead. A joint that slides without a limit has no longest place: it is taken as it stands and named. A part that is not in the model gives no length. The parts list adds 10% spare and rounds up to the next 10 mm: 420 mm is listed as 470 mm to cut.
 
-In the model the wires are thin lines in the colour of their net. They can be hidden, and they are not exported.
+In the model the wires are thin lines in the colour of their net. They can be hidden, and they are not exported. The list itself is written as `wiring-list.csv` by the export by process.
 
```
