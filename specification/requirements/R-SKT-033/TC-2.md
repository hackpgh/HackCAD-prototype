---
id: TC-2
title: Nothing moves
verifies: [C3, C4]
---

Framework: Qt Test.

**Given** the same sketch, and a second sketch opened afterwards.

**When** the switch is clicked.

**Then** every dimension line, arrow and leader has the same end points as before, the project has not changed, and the second sketch opens in the new style; the switch is no taller than 28 px and is hidden when no sketch is open.
