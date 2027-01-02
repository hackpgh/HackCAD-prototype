---
id: TC-8
title: Any size, and a hole on a corner
verifies: [C10]
---

Framework: GoogleTest.

**Given** the plate with corners at 8; and the same with a circle concentric with one rounded corner.

**When** the width goes through 300, 17, 1000, 20, 101, 100, 99 and 40; and with the circle through 140, 60 and 100.

**Then** no rule of the sketch is lost, the volume follows each width, and the circle stays on the centre of the corner.
