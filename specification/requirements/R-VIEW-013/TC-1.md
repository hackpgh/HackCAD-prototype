---
id: TC-1
title: Pan and Orbit with the left button
verifies: [C1, C2, C3, C4, C5]
---

Qt Test, shell.

**Given** the 100 mm box with its top face selected, in front view.
**When** "Pan" is clicked and the left button is dragged from a corner by 50 px; then "Orbit" is clicked and the left button is dragged by 50 px; then the left button is clicked on another face.
**Then** "Pan" is checked, the cursor is an open hand, then a closed hand during the drag, and the corner stays under the pointer within 1 px with no turn; clicking "Orbit" unchecks "Pan", the cursor shows turning arrows and the drag turns the view with vertical edges still vertical; the buttons sit under the corner widget and above the projection button; and the top face is still the only selection, with no hover highlight during either mode.
