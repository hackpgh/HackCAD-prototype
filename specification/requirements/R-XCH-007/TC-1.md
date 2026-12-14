---
id: TC-1
title: There and back
verifies: [C1, C2, C3]
---

GoogleTest, core.

**Given** a part with a 3 mm fillet, a 10 mm hole and a revolved boss, used twice in an assembly with the names "Left" and "Right".
**When** it is exported in both forms and brought back.
**Then** the files declare AP242 and AP214 in millimetres; the volume agrees within 0.001 % and the number of faces is equal; the hole is a cylinder of 10 mm diameter; and there is one part with two occurrences at the same positions.
