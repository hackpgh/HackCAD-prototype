---
id: TC-1
title: Two plates, one part
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a 200 x 120 x 12 mm plate placed twice, the second turned by 180 degrees at X = 300.

**When** a 10 mm hole is added to the plate, and the project is saved.

**Then** both instances have the hole, both positions are equal to before, and the file holds one plate and two references.
