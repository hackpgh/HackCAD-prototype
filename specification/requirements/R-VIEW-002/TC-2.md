---
id: TC-2
title: Orbit, pan, zoom in both styles
verifies: [C1, C2, C3, C4]
---

Qt Test, shell.

**Given** a 100 mm box with one corner under the pointer.
**When** the middle button is dragged, Shift and the middle button are dragged, and the wheel is turned; then again in Fusion style; then the trackpad gestures are sent.
**Then** in the default style the first turns the view with the corner fixed on screen within 1 px and vertical edges still vertical in front view, the second shifts it, and the third keeps the corner under the pointer within 1 px; in Fusion style the first two are swapped; and the gestures do the same as their mouse equivalents.
