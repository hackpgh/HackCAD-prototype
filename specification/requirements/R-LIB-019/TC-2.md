---
id: TC-2
title: A card dropped on the sketch, as a reference
verifies: [C2, C5, C6, C10]
---

Framework: Qt Test.

**Given** an open sketch, and the card of the NEMA 17 motor.

**When** the card is dropped on the canvas, With inner edges ticked, Show as reference chosen and the shape placed; the project is saved and opened with a library that lacks the motor.

**Then** the chooser is open with the sides above the two choices and nothing is added before a choice; the reference is violet and dashed, is listed under References by the part, its size and its side, bounds no region and is not in a DXF export; it is still there after opening; a side without a shape is grey with its reason.
