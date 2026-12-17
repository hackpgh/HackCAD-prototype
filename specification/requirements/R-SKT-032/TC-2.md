---
id: TC-2
title: Text direction
verifies: [C4]
---

Framework: Qt Test.

**Given** one horizontal, one vertical and one aligned dimension at 30°.

**When** the layout is computed.

**Then** all three texts have an angle of 0; the first breaks its line and the second stands beside it, 4 px clear of it.
