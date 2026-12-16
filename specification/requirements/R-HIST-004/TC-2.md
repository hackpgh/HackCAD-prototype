---
id: TC-2
title: Names survive edits, renames and reordering
verifies: [C2, C3, C4]
---

GoogleTest `names.survive_edits_renames_and_reordering`.

**Given** the part of TC-1 with a fillet of 2 mm on one vertical edge and an independent hole.

**When** in turn, the width becomes 120 mm, the extrude is renamed "Base", the hole is moved before the fillet, and the kernel adapter returns its faces in reversed order.

**Then** each time, every face has the same name as before and lies where the edit puts it.
