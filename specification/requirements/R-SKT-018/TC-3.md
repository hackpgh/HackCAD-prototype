---
id: TC-3
title: Hide one mark
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** a rectangle whose top edge is horizontal.

**When** the eye of that row is clicked, the top edge is dragged, and the project is saved and reopened.

**Then** the mark is hidden, the edge stays level during the drag, and the mark is still hidden after reopening.
