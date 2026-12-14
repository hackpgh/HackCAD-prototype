---
id: TC-1
title: Only the missing holes
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** an 80 × 80 × 6 mm plate with a Ø22.5 bore in the middle.

**When** a NEMA 17 is joined to the bore; then moved by 10 mm; then deleted.

**Then** four screw holes are added and no second bore; after the move, bore from the footprint and holes are at the new place and the old bore stays; after deleting only the first bore is left. The history had one step "Footprint · NEMA 17".
