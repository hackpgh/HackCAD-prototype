---
id: TC-2
title: Open from the list
verifies: [C3, C4]
---

Qt Test.

**Given** the same part, with the fillet radius set to r_top.

**When** the round is right-clicked, Edit chosen, the second entry hovered and the first clicked.

**Then** the first entry reads "Fillet 2 — r_top"; hovering highlights the side faces of the extrude; the click opens Fillet 2 with "Editing step 3 of 5 · Fillet 2".
