---
id: TC-6
title: Navigation page lists the gestures
verifies: [C13]
---

Qt Test, shell.

**Given** the Settings dialog open on "Navigation".
**When** the page is read in SketchUp style and in Fusion style.
**Then** under "Mouse and trackpad" it lists the left drag as orbit, the Option (Alt) left drag as pan, the Shift left drag as select with a box, scrolling up and down as zoom, scrolling sideways as pan, scrolling with Option (Alt) as orbit, with Control as pan, and the pinch as zoom, the same in both styles; and on macOS it shows the line about macOS Zoom and Control with scrolling, which is absent on Windows and Linux.
