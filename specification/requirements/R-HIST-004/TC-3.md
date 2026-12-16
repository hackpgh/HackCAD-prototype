---
id: TC-3
title: Divided and merged faces
verifies: [C6, C7]
---

GoogleTest `names.of_a_divided_face` and `names.of_merged_faces`.

**Given** the part of TC-1.

**When** (a) a 10 mm wide slot is cut across the whole top; (b) instead, a second block is joined so that its side lies in the same plane as `extrude-1/line-1/side` and the two become one face.

**Then** (a) both top pieces have the name `…/end`, and their neighbour lists differ in line-2 and line-4; (b) the merged face is found by the name from extrude-1 and by the name from the second block.
