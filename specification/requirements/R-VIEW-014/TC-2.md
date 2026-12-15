---
id: TC-2
title: Free rotation and back upright
verifies: [C4, C5, C7, C8]
---

Qt Test, shell.

**Given** the box in front view with the axis widget showing.
**When** the inside of the widget is dragged straight up across its full width; then the ring is dragged a quarter of the way round; then the middle button is dragged by 1 px; then the view goes to bottom with key 6 and the widget is dragged slightly.
**Then** the first drag turns the model by 180° ± 1°, so that its top faces the bottom of the screen; the ring drag tilts the horizon; the middle-drag first turns the model upright within 300 ms, keeping the view direction within 0.5°, with vertical edges vertical afterwards; and the bottom label shows in the bottom view and goes as soon as the drag tilts it.
