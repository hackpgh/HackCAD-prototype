**Requirement.** A board that is in no library is described by a few measurements: length, width, thickness, mounting holes, ports and the height of its tallest part. Four holes are given by their spacing and are centred, so a 100 × 70 mm board with holes 92 × 62 mm apart has them 4 mm from each edge. Each hole can be moved afterwards. A hole outside the board is refused.

Ports are added by clicking an edge and typing width, height and height above the board.

Sizes can be typed in any unit. An inch project accepts "100 mm" and keeps it as typed. The board is a reference: it is not exported or listed as a part to buy, but enclosures use it like any other board.

**Rationale.** The mill's own controller is not in the library, and these few numbers are enough for standoffs and openings (SRC-23#p13).

**Verification.** Core tests compute the hole positions and refusals. A shell test repeats the first half of step 12 of the mill stand in an inch project.
