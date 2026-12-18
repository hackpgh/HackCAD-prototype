---
id: TC-1
title: Hovering a row makes its geometry stand out
verifies: [C1, C2, C3, C5]
---

Framework: Qt Test.

**Given** a sketch of a 100 × 60 rectangle and a circle, fully defined but for the circle's position, with the rule "Top edge and bottom edge are parallel" in the Constraints list.

**When** the pointer rests on that row for 60 ms, then leaves the list.

**Then** while it rests, the view's layers hold the top and bottom edges 4 px wide in the hover edge colour over a 12 px layer of that colour at 35 % opacity, a 9 px dot at each of their four end points, and the left and right edges, the circle, the glyphs and the size labels at 35 % opacity; 60 ms after the pointer leaves, the layers are as before the hover.
