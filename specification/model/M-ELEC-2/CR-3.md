---
id: M-ELEC-2.CR-3
target: M-ELEC-2
kind: correction
version: pending
date: 2026-12-28
issue: "#119"
summary: "as built (#119): a layout keeps the net of each power rail; holes and the groups they join follow from type and size"
from: 8ea5f079a40e
to: 5fd4e4b83c66
---

## Clauses

@ F5 edit
~ placements: list<Placement> — part designator, rotation, and the hole of each pin on a proto [-board,-]{+board ("a18", "+3", "bottom-3"),+} or X and Y from the board's centre, the side and a typed height on a milled one
@ F17 insert after F16
+ rails: map · optional — the net of each power rail of a proto board: + and - at the top, bottom+ and bottom-; a rail that is not listed has no net
@ I4 edit
~ On a breadboard, [-perfboard-]{+perfboard, stripboard+} or [-stripboard-]{+bus-pattern board+} every pin MUST sit on the 0.1 in grid

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-One physical layout of the circuit: a milled board, perfboard, stripboard, bus-pattern board or breadboard, or a reference board linked from KiCad or typed from measurements. Several can exist for the same netlist (SRC-15#p47). Pads are not kept here: they follow from the library part and where it sits. It holds where parts sit and how copper, wires, bridges and cuts run. A milled board becomes a part with component bodies, so it can be placed in an assembly and enclosed.
+One physical layout of the circuit: a milled board, perfboard, stripboard, bus-pattern board or breadboard, or a reference board linked from KiCad or typed from measurements. Several can exist for the same netlist (SRC-15#p47). Pads are not kept here: they follow from the library part and where it sits. It holds where parts sit and how copper, wires, bridges and cuts run. The holes of a proto board and the groups they join are not kept either: they follow from its type and size. A milled board becomes a part with component bodies, so it can be placed in an assembly and enclosed.
```
