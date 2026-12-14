---
id: TC-1
title: The gantry
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** two side plates, a beam and wheel kits joined by fixed joints, grouped as Gantry.

**When** a slider joint with limits 0 to 400 mm is added and set to 150.

**Then** every member moves by 150 mm and keeps its place within the group.
