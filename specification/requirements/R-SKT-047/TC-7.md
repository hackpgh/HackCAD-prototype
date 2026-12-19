---
id: TC-7
title: The label can be read over the planes, from every side
verifies: [C6]
---

Framework: Qt Test.

**Given** a project with only a sketch of a 40 × 24 mm rectangle on the Top plane, selected outside sketch mode, so the origin planes are drawn; in the Light, Dark and High contrast themes, at 100 % and 200 %, off the screen and in a window where the renderer draws into the window.

**When** the view looks from the isometric direction and from three directions turned about it, each with the origin planes behind the label.

**Then** in the picture the label's box holds text across at least three quarters of its width and almost half its height, with a contrast of at least 4.5:1 to the box; and no widget that Qt paints in the window covers the label, while screen readers still find the label "SCR-MODEL-01.E7".

Test: `viewport_label_test` `readableOverThePlanes`.
