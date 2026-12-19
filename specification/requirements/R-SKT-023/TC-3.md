---
id: TC-3
title: The card opens and Esc keeps the old
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** the two halves in an open sketch.

**When** a width of 50 is added as a rule (the Dimension tool places the width the halves decide as a reference, R-SKT-049 C6); the view is zoomed; Esc is pressed.

**Then** three dimensions have the conflict style, the card is within 200 pixels of them and stays through the zoom; after Esc the card is closed and the width is not dimensioned.
