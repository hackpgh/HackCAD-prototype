---
id: SCR-MODEL-08
title: Hole
status: active
version: pending
rev: 4
area: MODEL
maturity: draft
serves: [F-FEAT-5]
satisfies: [F-FEAT-5.AC1, F-FEAT-5.AC2, F-FEAT-5.AC3, F-FEAT-5.AC4, F-FEAT-5.AC5, F-FEAT-5.AC6]
source: [SRC-18#p25, SRC-20#p10, SRC-20#p11, SRC-22#p8, SRC-27#p16]
hash: d6017ad026d2
pins: [definition@0.12.3]
---

E1: Type | Simple, Counterbore, Countersink, Tapped, Heat-set insert, Slot | picture of the section beside each, in two columns.
E2: Screw or insert | list of sizes from the library, the inserts for Heat-set insert | fills in the diameters; "Custom" unlocks them.
E3: Sizes | diameter for every type; head for Counterbore and Countersink; depth of head for Counterbore | the library's values in mm, editable only with Custom.
E4: Depth | a list of Through or Depth, with the depth's value beside Depth; Insert length for a Heat-set insert | Through is the default for Simple, Counterbore, Countersink and Slot, a depth of 10 mm for Tapped, the insert's length for Heat-set insert.
E5: Position | how many holes are placed, with a cross that takes them away, and X and Y in mm of the last one, measured from the project's origin as seen on the face; a pattern (E8) is placed about the middle of a round edge and stays there; for a single hole sketch points and a round edge are not in the panel yet | each click on the same flat face adds a position, and several positions make one step; a click on another face starts again there.
E6: Thread | Shown only, or Modelled | Tapped only; Shown only is the default.
E7: Slot | Length (±), 5 mm by default, and Direction as an angle in degrees from X | Slot only; a line or an edge cannot be picked for the direction yet.
E8: Pattern | None, or a router base of the library, the member's own measured plates among them | only in projects whose shelves have Router bases; places all holes of that pattern at once about the middle of the round edge, or the point, that is clicked, and fills in the hole size; it cannot be turned.
S1: no position: "Click a face, a sketch point or a round edge".
S2: off the face: the ghost is red, "This hole misses the part"; OK is off and Enter adds nothing.
S3: too deep for a blind hole: the ghost and the warning are amber, "Breaks through the other side"; OK still works.
S4: modelled thread finer than the printer can make: amber, "This thread may not print: use a heat-set insert".
I1: entry: H, the toolbar or command search, with or without a face selected; the holes are placed by clicking the face.
I2: changing the type keeps the position and, where the size exists for it, the screw.
A1: the list of sizes can be searched by typing ("M3").
