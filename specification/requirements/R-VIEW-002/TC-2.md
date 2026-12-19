---
id: TC-2
title: Orbit, pan, zoom in both styles
verifies: [C1, C2, C3, C4]
---

Qt Test, shell.

**Given** a 100 mm box with one corner under the pointer.
**When** the middle button is dragged, Shift and the middle button are dragged, and the wheel is turned; then again in Fusion style; then, in each style, two-finger scroll events (with a scroll phase and a pixel delta) are sent up and down with no modifier, with Option (Alt), and with Control, and a pinch is sent.
**Then** in the default style the first turns the view with the corner fixed on screen within 1 px, also when the press is just outside the corner or an edge, and vertical edges still vertical in front view, the second shifts it, and the third keeps the corner under the pointer within 1 px; in Fusion style the first two are swapped; in both styles the plain up-and-down two-finger drag and the pinch zoom with the corner under the pointer within 1 px, the Option (Alt) drag orbits with vertical edges still vertical, and the Control drag pans without turning or zooming.
