---
id: TC-7
title: Moving the view in the middle of a shape
verifies: [C13]
---

Framework: Qt Test, `viewport_drawing_test`.

**Given** the Circle tool with its centre placed at (5, 10).

**When** the view is zoomed with the wheel, orbited with the middle button, panned in Pan mode, orbited in Orbit mode and tilted by 20° in perspective, and then the place (5, 22) is clicked.

**Then** one circle exists, around (5, 10) with a radius of 12 mm.
