---
id: SCR-MODEL-08
title: Hole
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-5]
satisfies: [F-FEAT-5.AC1, F-FEAT-5.AC2, F-FEAT-5.AC3, F-FEAT-5.AC4, F-FEAT-5.AC5, F-FEAT-5.AC6]
source: [SRC-18#p25, SRC-20#p10, SRC-20#p11, SRC-22#p8, SRC-27#p16]
hash: b58c19cd7b19
pins: [definition@0.2.0]
---

E1: Type | Simple, Counterbore, Countersink, Tapped, Heat-set insert, Slot | picture of the section beside each.
E2: Screw or insert | list of sizes from the library | fills in the diameters; "Custom" unlocks them.
E3: Sizes | diameter, head, depth of head | shown for every type, editable only with Custom.
E4: Depth | value, or Through | Through is the default for Simple.
E5: Position | X and Y from the face's origin, sketch points, or "Centred on" a round edge | several positions make one step.
E6: Thread | Shown only, or Modelled | Tapped only; Shown only is the default.
E7: Slot | Length (±) and Direction | Slot only.
E8: Pattern from a part | a library part's hole pattern | places all holes of that pattern.
S1: no position: "Click a face, a sketch point or a round edge".
S2: off the face: the ghost is red, "This hole misses the part".
S3: too deep for a blind hole: amber, "Breaks through the other side"; OK still works.
S4: modelled thread finer than the printer can make: amber, "This thread may not print: use a heat-set insert".
I1: entry: H, with or without a face selected.
I2: changing the type keeps the position and, where the size exists for it, the screw.
A1: the list of sizes can be searched by typing ("M3").
<!-- file: prose.md -->
The member chooses what goes in the hole. The numbers are always visible, so the member can check them, and locked unless Custom is chosen.
