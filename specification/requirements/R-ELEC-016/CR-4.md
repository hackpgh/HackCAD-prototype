---
id: R-ELEC-016.CR-4
target: R-ELEC-016
kind: correction
version: pending
date: 2027-01-01
issue: "#129"
summary: "As built (#129): Promote reads the breadboard into the circuit, names the rails and makes a milled board or a perfboard, a jumper hops over what is in the way, 0.2 in for the night light instead of 0.3 in, belongs to the board and not to the library, and Assist offers it where it finds no way"
from: 3df4c8d14638
to: 656cad70d9c9
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -10,3 +10,3 @@
 
-**As built (#125).** The counts above are those of the night light that comes with HackCAD; jumper pads follow with the jumpers (#129). Copper on a board is traces, pads and vias; there are no filled areas and no copper text. The revision mark counts what is milled: copper with its nets, holes, outline, cut-outs, thickness, rules, bit and depth, rounded to 0.00001 mm; names and silkscreen do not count, and undoing the edit makes the job current again. The gaps are worked out from the board as it is now, also before the job is updated. Update job brings back an operation that the member deleted (switching it off keeps it off). When copper comes to a side that had none, or the last copper leaves a side, the job needs other setups, so HackCAD asks before it makes the job anew. What the job leaves out is listed with its place and does not stop the job. Mill this board never makes a second job for a board that has one.
+**As built (#125).** The counts above are those of the night light that comes with HackCAD; a jumper (R-ELEC-018) adds its two holes of 0.9 mm and its two pads, which the isolation leaves whole, and makes the job out of date. Copper on a board is traces, pads and vias; there are no filled areas and no copper text. The revision mark counts what is milled: copper with its nets, holes, outline, cut-outs, thickness, rules, bit and depth, rounded to 0.00001 mm; names and silkscreen do not count, and undoing the edit makes the job current again. The gaps are worked out from the board as it is now, also before the job is updated. Update job brings back an operation that the member deleted (switching it off keeps it off). When copper comes to a side that had none, or the last copper leaves a side, the job needs other setups, so HackCAD asks before it makes the job anew. What the job leaves out is listed with its place and does not stop the job. Mill this board never makes a second job for a board that has one.
 
```
