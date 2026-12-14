**Requirement.** Select something blue and arrows show where it can still go. A rectangle with no position shows arrows in four directions. A rectangle that is held in place and has its width but no height shows one up-down arrow on its top edge. Something that can turn shows a curved arrow. A fully defined item shows none.

The arrows change as rules are added. They keep the same size at any zoom, and they are signs, not handles: a click goes to the geometry below them.

**Rationale.** The two rectangles are SRC-18's own examples. Seeing the direction tells the member what kind of size or rule is missing.

**Verification.** The arrow items of the two rectangles in SRC-18 are read and compared.

- TC-1 (Qt Test): A floating rectangle.
- TC-2 (Qt Test): Only the height is free.
- TC-3 (Qt Test): Nothing free.
- TC-4 (Qt Test): Arrows are not in the way.
- TC-5 (Qt Test): A line that can turn.
