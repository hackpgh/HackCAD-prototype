---
id: TC-1
title: The button and its words
verifies: [C1, C2, C9]
---

Framework: Qt Test.

**Given** Sketch 1, a 100 × 60 mm rectangle on the Top plane that an extrude of 20 mm uses, open, at 100 % and at 200 % interface scale.

**When** the hint bar is read, the pointer rests on the button, Tab reaches it, and it is clicked.

**Then** the button is 24 × 24 px (48 × 48 px at 200 %), at the right end of the hint bar after the mark filter and the Guided · Standard switch, with a picture and no text, named "Show bodies" and on, framed and filled; its tooltip reads "Hide bodies: see only the sketch" by pointer and by keyboard; after the click it is off, without frame or background, and its tooltip reads "Show bodies: see the sketch on the model".
