---
id: TC-6
title: Navigation page lists the gestures
verifies: [C13]
---

Qt Test, shell.

**Given** the Settings dialog open on "Navigation".
**When** the page is read in SketchUp style and in Fusion style.
**Then** it lists scrolling with no modifier as zoom, with Option (Alt) as orbit, with Control as pan, the pinch as zoom, and the Option (Alt) left drag as the middle button, the same in both styles; and on macOS it shows the line about macOS Zoom and Control with scrolling, which is absent on Windows and Linux.
