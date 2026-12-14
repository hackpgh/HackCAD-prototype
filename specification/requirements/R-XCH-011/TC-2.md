---
id: TC-2
title: Operations
verifies: [C3, C4]
---

GoogleTest, core.

**Given** the plate with the outline as Cut, one line as Score and the word as Engrave, using the "HackPGH laser" profile.
**When** it is exported.
**Then** there are three groups with the IDs `CUT`, `SCORE` and `ENGRAVE`; their colours are the profile's; cut and score have `fill="none"` and the profile's width; and the word is filled.
