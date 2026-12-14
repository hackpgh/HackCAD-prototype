---
id: TC-2
title: Pictures and movement
verifies: [C2, C4]
---

Framework: Qt Test.

**Given** the table with the reduced-motion setting off and then on.

**When** Drivers is clicked each time.

**Then** the last camera and size change ends within 400 ms, and in one frame; each row has a 160 × 110 picture.
