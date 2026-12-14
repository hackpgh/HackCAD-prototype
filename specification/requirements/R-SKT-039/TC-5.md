---
id: TC-5
title: Cancel
verifies: [C9]
---

Framework: Qt Test.

**Given** a ghost being placed.

**When** Esc is pressed; then a placement is finished and undo is pressed once.

**Then** the number of sketches is the same as before each time.
