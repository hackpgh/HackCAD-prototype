---
id: TC-1
title: Glyphs of short curves give way
verifies: [C1, C3]
---

Framework: Qt Test.

**Given** a 60 × 30 mm rectangle with its horizontal, vertical and perpendicular rules, at 100 % interface scale, zoomed so that its short side is 50 px on screen.

**When** the view is zoomed out until the short side is 30 px, then in until it is 38 px, then 42 px.

**Then** at 50 px all glyphs are drawn; at 30 px and at 38 px the glyphs of the short sides are left out and those of the long sides (60 px and 76 px) are drawn; at 42 px all are drawn again. At 200 % interface scale the same happens at twice the pixel sizes.
