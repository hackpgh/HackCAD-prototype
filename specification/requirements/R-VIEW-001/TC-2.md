---
id: TC-2
title: Changes and resizing
verifies: [C3, C4]
---

Qt Test, shell.

**Given** the box.
**When** its height changes to 20 mm; then the window is resized from 1280 × 800 to 1920 × 1080; then the screen scale is set to 200 %.
**Then** the new shape is drawn within 100 ms of the event; the drawing surface matches the viewport's pixel size each time; and a circle has equal width and height within 1 px.
