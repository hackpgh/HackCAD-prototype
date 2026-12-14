---
id: TC-3
title: A wide letter
verifies: [C3, C4, C5, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a letter with a 40 mm wide stroke in 12 mm stock and a 60 degree bit with a 15 mm cutting length.

**When** it is V-carved.

**Then** no cut is deeper than 11 mm, the floor is flat there, the place is reported, and nothing is cut outside the edge by more than 0.02 mm.
