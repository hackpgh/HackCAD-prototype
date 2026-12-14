---
id: TC-2
title: The same on the badges
verifies: [C4, C5, C6]
---

Framework: Qt Test.

**Given** the same rectangle with Each its own at 5.

**When** in the viewport the two top badges are Shift-clicked and Make equal is chosen; then the bottom left badge is dragged onto the bottom right one.

**Then** the top corners share one letter and the bottom corners another, on the map as well.
