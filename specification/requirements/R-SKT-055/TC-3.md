---
id: TC-3
title: The looks, the scale and picking
verifies: [C4, C6, C7]
---

Framework: Qt Test.

**Given** an open sketch with its bodies shown and hidden, at 100, 125, 150 and 200 % interface scale, in the light, dark and high contrast looks.

**When** the view is panned and zoomed, a click is made on a label, and the contrast of the text against the canvas is read.

**Then** the type is 11 px (22 px at 200 %), the labels are redrawn within one frame, lie under the shapes and over the grid, take no click, stay while the bodies are hidden, and have a contrast of at least 4.5 to 1 in each look.
