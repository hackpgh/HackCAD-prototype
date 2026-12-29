**Requirement.** A hole step has a type (Simple, Counterbore, Countersink, Tapped, Heat-set insert or Slot), a screw or insert, a depth, and one or more positions. The sizes come from the library entry of the screw or insert, each with its source; the step remembers "M3 socket head", not the numbers, so changing to M4 changes every size. A screw's size can be typed over; it is marked as the member's own and can go back to the standard. With Custom the member types all of them. A hole goes Through all material in its path or to a depth; the depth is measured where the hole has its full diameter (a tapped hole's depth is that of its thread, and it is drilled three pitches deeper), and a drilled hole ends in a 118° point, while the hole for an insert and a slot end flat. A countersink is just deep enough for the screw head to be level with the surface. Holes are placed by X and Y on a flat face (measured from the project's origin, as seen on that face), on sketch points, or centred on a round edge, and follow these. A slot has the width of the hole, and "±1.5" lets the screw move 1.5 mm to each side.

A blind hole that breaks through gets an amber warning; a hole that misses the part is red.

The tables hold M2 to M12, #4 to 1/2 in in UNC and UNF, M2 to M5 heat-set inserts and the 1/4-20 insert. R-MACH-004 and R-MACH-005 say where the sizes of the screws come from.

**Rationale.** Choosing the screw instead of looking up diameters removes a common mistake (SRC-18#p25).

**Verification.** Measures of a hole of each type.
