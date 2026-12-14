---
id: TC-2
title: An assembly
verifies: [C2]
---

GoogleTest, core.

**Given** a STEP assembly "Bracket assy" with one "Plate" (blue) and four occurrences of "M3 screw".
**When** it is imported.
**Then** there are two distinct parts with these names, the plate is blue, and five bodies or instances stand at the file's positions within 0.001 mm.
