---
id: TC-4
title: The copy follows the design
verifies: [C10]
---

**Given** a small design with one screen and shared parts, and the project's own design where it is at hand.
**When** `build.screen_clauses` and `screen_clauses` run.
**Then** the copy has every E clause and names those without a picture; after a clause changes, the check fails and names the screen; without the design it is skipped.
