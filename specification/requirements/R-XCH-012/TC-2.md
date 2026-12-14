---
id: TC-2
title: Kerf
verifies: [C5]
---

GoogleTest, core.

**Given** a 100 × 60 mm rectangle with a 6 mm hole and an engraved line, and a kerf of 0.2 mm.
**When** it is exported.
**Then** the outline measures 100.2 × 60.2 mm, the hole 5.8 mm, and the line is unmoved.
