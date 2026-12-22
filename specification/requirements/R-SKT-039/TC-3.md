---
id: TC-3
title: Change the placement
verifies: [C5]
---

Framework: GoogleTest.

**Given** the placed copy.

**When** its rotation is set to 180° and its position to (10, −5) with the command place_copy (no screen changes a placement yet), and the file is saved and reopened.

**Then** the holes are where the new placement puts them, and the stored placement has the five fields.
