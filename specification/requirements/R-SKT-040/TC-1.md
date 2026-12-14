---
id: TC-1
title: Drop and choose
verifies: [C2, C3, C4, C5]
---

Framework: Qt Test.

**Given** an open sketch with 4 entities, and a sketch card "Case openings" with 6.

**When** the card is dropped on the canvas; each choice is hovered; Add to this sketch is clicked; undo is pressed.

**Then** no choice has the default state; the previews have the styles `sketch` and `reference`; the sketch has 4 entities until the click, then 10, and 4 after the undo.
