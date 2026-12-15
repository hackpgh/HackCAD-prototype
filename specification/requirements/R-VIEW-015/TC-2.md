---
id: TC-2
title: Tooltips and names
verifies: [C6, C7, C8, C10]
---

Qt Test, shell.

**Given** the cube showing and the perspective view.
**When** the pointer rests on each button; then each is reached with Tab; then the switch and the projection button are clicked; then a sketch is opened.
**Then** each shows the tooltip of SCR-SHELL-06 for its state, by pointer and by keyboard, with Option on macOS and Alt elsewhere; the names are "Show axes", "Pan", "Orbit" and "Perspective", and after the clicks "Show view cube" and "Orthographic"; Tab goes through them in the order of the row after the widget; and while the sketch is open the projection button's tooltip does not name O. No tooltip covers a button of the row, at the bottom of the screen either, and none is left after its button was clicked or hidden, or the widget was swapped.
