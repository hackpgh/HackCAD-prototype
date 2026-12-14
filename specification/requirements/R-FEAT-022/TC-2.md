---
id: TC-2
title: Wall too thin
verifies: [C5]
---

GoogleTest.

**Given** the same solid with a 0.8 mm wall.

**When** the enclosure is made.

**Then** it is refused, because the lip would be 0.3 mm thick, and 1.0 mm is named as the smallest wall.
