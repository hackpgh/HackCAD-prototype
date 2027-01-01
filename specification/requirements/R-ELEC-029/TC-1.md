---
id: TC-1
title: Following in both directions
verifies: [C3, C4, C5]
---

GoogleTest.
Given a case with a 110 × 66 mm window and a display on a board (a module stands in for it: the library has no display yet, #124), when the display is placed from the window, then the centres agree to within 0.001 mm and the direction is Case → Part.
When the window is moved by 5 mm, then the display has moved by 5 mm.
When the direction is reversed and the display moved by 3 mm, then the window has moved by 3 mm.
Given a round opening and a switch, then the axes of both are the same.
