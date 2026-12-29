---
id: M-ELEC-2.CR-2
target: M-ELEC-2
kind: correction
version: pending
date: 2026-12-28
issue: 116
summary: "as built (#116): what a milled board keeps: outline around its centre, places on it, vias, holes, keep-out areas, the bit"
from: d163238a73eb
to: 8ea5f079a40e
---

## Clauses

@ F3 replace
- outline: OutlineRef — sketch, standard size or linked outline
+ outline: OutlineRef — of a milled board a rectangle with a corner radius around the board's centre, or the ID of a closed sketch; for others the standard size, or a linked outline
@ F4 edit
~ layers: int — 1 or 2 copper [-layers-]{+layers; one is on the bottom+}
@ F5 replace
- placements: list<Placement> — part designator, the hole of each pin and rotation
+ placements: list<Placement> — part designator, rotation, and the hole of each pin on a proto board, or X and Y from the board's centre, the side and a typed height on a milled one
@ F6 edit
~ traces: list<Trace> · optional — net, layer, width, points and locked flag; also vias {+with net, place, hole +}and [-pads-]{+ring+}
@ F10 replace
- rules: map — width and clearance, taken from the milling bit and depth
+ rules: map — the milling bit (kind, angle and tip or diameter, depth) and a typed width and clearance; the values in force are worked out from them and not kept
@ F14 insert after F13
+ thickness: number · optional — of a milled board in mm, 1.6 unless typed
@ F15 insert after F14
+ holes: list<Hole> · optional — mounting holes of a milled board: place and diameter
@ F16 insert after F15
+ keepOuts: list<Area> · optional — corners of areas without copper
@ R2 edit
~ body: → M-PART-1 (0..1) — its 3D [-form-]{+form: a part+} with {+one step for the board and one for each +}component[- bodies-]

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-One physical layout of the circuit: a milled board, perfboard, stripboard, bus-pattern board or breadboard, or a reference board linked from KiCad or typed from measurements. Several can exist for the same netlist (SRC-15#p47). It holds where parts sit and how copper, wires, bridges and cuts run. It becomes a part with component bodies, so it can be placed in an assembly and enclosed.
+One physical layout of the circuit: a milled board, perfboard, stripboard, bus-pattern board or breadboard, or a reference board linked from KiCad or typed from measurements. Several can exist for the same netlist (SRC-15#p47). Pads are not kept here: they follow from the library part and where it sits. It holds where parts sit and how copper, wires, bridges and cuts run. A milled board becomes a part with component bodies, so it can be placed in an assembly and enclosed.
```
