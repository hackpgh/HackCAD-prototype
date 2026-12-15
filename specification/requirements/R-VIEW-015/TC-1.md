---
id: TC-1
title: One small row under the widget
verifies: [C1, C2, C3, C4, C5, C9]
---

Qt Test, shell.

**Given** a project with a box, zoomed in so that it lies behind the row, in the light, dark and high contrast themes.
**When** the corner is read and drawn with the cube and with the axes, at 100 % and 200 % and at the smallest window; then the pointer rests on "Pan", "Pan" is turned on, and the projection changes.
**Then** the four buttons stand in one row in the order switch, Pan, Orbit, projection, inside the viewport, at most 4 px under the widget and centred on it within 1 px, 24 × 24 px at 100 % and 48 × 48 px at 200 %, with no text; a button at rest has no frame and no background, and "Pan" while on has both; the switch shows the other widget and the projection button the projection that is on; and every picture has a contrast of at least 3:1 to what is behind it.
