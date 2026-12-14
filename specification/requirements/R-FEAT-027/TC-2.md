---
id: TC-2
title: Open outlines
verifies: [C4, C5]
---

GoogleTest.

**Given** a DXF with 14 closed outlines, one with a 0.005 mm gap and one with a 2 mm gap.

**When** it is dropped, engraved, and "Close gaps" is clicked.

**Then** the report says 14 closed and 2 open with their end points; 14 are engraved, then 15.
