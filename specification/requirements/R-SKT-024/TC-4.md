---
id: TC-4
title: Preview and undo
verifies: [C6, C7]
---

Framework: Qt Test.

**Given** the open card.

**When** Keep new is hovered, then clicked, and undo is pressed once.

**Then** a ghost 50 wide is shown while hovering; after the undo the sketch has both halves at 30, no width and no card.
