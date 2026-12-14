---
id: TC-1
title: A plate in both versions
verifies: [C1, C2, C3, C5]
---

GoogleTest, core, and an independent DXF reader in CI.

**Given** a 100 × 60 mm plate with 5 mm corner radii and two 6 mm holes, using the "Plain" profile with the layers CUT and ENGRAVE, and a line marked Engrave.
**When** its face is exported in both versions.
**Then** the versions are AC1015 and AC1009; both open in the reader without an error; `$INSUNITS` is 4; the extents are 100 × 60; layer CUT holds 4 LINE, 4 ARC and 2 CIRCLE; and ENGRAVE holds 1 LINE.
