---
id: TC-1
title: Only what is in front
verifies: [C1, C2, C5]
---

Qt Test, shell (SRC-26#p14, step 13).

**Given** a table with a front apron, a back apron and a lift panel between them, in front view.
**When** the lift panel is selected.
**Then** the front apron's fill is 12 ± 2 % and its edges are dashed; the back apron is drawn as before; the panel is solid with a blue outline; and the status block reads "Parts in front are see-through: 1" with the name of the apron.
