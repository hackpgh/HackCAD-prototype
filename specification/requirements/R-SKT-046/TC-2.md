---
id: TC-2
title: Short dimensions give way
verifies: [C2, C3]
---

Framework: Qt Test.

**Given** a 100 mm line with a length dimension and a 10 mm circle with a diameter dimension, zoomed so that the line is 200 px on screen.

**When** the view is zoomed out until the circle is 20 px across, then in until it is 26 px, then 30 px.

**Then** at 20 px and 26 px the diameter's label, lines and arrows are not drawn while the line's dimension is; at 30 px the diameter is drawn again.
