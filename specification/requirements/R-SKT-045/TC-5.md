---
id: TC-5
title: It does not fit
verifies: [C8, C9]
---

Framework: Qt Test.

**Given** a lid 2 mm thick and an interface with a depth of 3.

**When** the panel is open with nothing drawn; a circle is drawn; OK is tried.

**Then** OK is disabled at first; then the ghost is red with "The cut goes through Lid, which is only 2 mm thick", and neither part changes.
