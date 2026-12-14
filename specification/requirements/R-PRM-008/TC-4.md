---
id: TC-4
title: Change all or just this
verifies: [C5]
---

Framework: Qt Test.

**Given** the same two uses, wall = 2.

**When** the width label is double-clicked and 3 is typed; then "Change only this size" is chosen and 4 is typed.

**Then** first both are 3 and wall is 3; then the width is 4, and the extrude and wall are 3.
