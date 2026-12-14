**Requirement.** Enclosure builds a printable case around a board: a base with standoffs and a lid. It works for drawn, linked, proto and reference boards and for mounting plates.

- The wall is 2 mm and the gap around a board 1 mm, unless changed. A mounting plate has no gap. A 100 × 70 mm board therefore gets a case of 106 × 76 mm, and the slider's 74 × 66 mm plate one of 78 × 70 mm.
- The inside height is the standoffs, the board, its tallest part and 2 mm of room.
- A standoff stands under every mounting hole, for a screw or a heat-set insert. A board without holes rests on corner supports.
- The lid snaps on or is screwed, with the clearance of the member's printer.
- A 30 or 40 mm fan gets a grille and screw holes in the lid.
- A wall the printer cannot print is refused.

All values are filled in from the start, and the preview shows both bodies with the lid lifted. The case is one step in History and follows the board when it changes.

**Rationale.** The plate's 78 × 70 mm result is in the source and only works without a gap (SRC-27#p21). The 1 mm gap for boards, 2 mm of room, 5 mm standoffs and fan hole spacing are assumed; the latter are the usual sizes of such fans.

**Verification.** Core tests check the sizes, the bodies and an edit of the board. A shell test encloses the mill's controller as in step 12 of the mill stand.
