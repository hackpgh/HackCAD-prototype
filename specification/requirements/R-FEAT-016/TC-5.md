---
id: TC-5
title: Change the screw
verifies: [C2, C7]
---

Qt Test.

**Given** a counterbore for M3 with locked sizes.

**When** M4 is chosen; then Custom, and 4.6 is typed for the bore.

**Then** the bore shows 4.5 and the head size of M4; with Custom the field is free and the bore becomes Ø4.6.
