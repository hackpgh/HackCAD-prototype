**Requirement.** Metal stock works like lumber. There are six shapes: flat bar, plate, round, square, tube (round or square) and angle. Each has at least five inch and five metric sizes, and comes in aluminium 6061-T6, steel 1018, stainless 304 or brass 360. Pick a size, give a length, and a solid with exactly that section appears; tubes are hollow. The part remembers the stock and the alloy for its drawing and for the CNC job. `stock.thickness` and `stock.width` work as they do for wood. A space can add its own sizes. A length of zero or an impossible tube wall is refused.

**Rationale.** MC-1 asks for inch and metric sizes of these shapes (SRC-15#p20). The sources give no sizes or alloys: the lists are assumed and should be checked against what the space's supplier sells. Real angle has rounded inside corners; square ones are a simplification.

**Verification.** GoogleTest on section areas.
