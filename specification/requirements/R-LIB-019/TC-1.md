---
id: TC-1
title: A nut pocket from the library rail
verifies: [C1, C4, C7, C8, C9]
---

Framework: Qt Test.

**Given** a sketch open on the top face of a printed box, and the details of the metric hex nut with M3 chosen.

**When** Top and Add to this sketch are clicked, the canvas is clicked at (10, 5), the sketch is finished and its region cut 2.4 mm deep; the sketch is opened again; undo is pressed until the shape is gone.

**Then** a hexagon 5.5 mm across its flats is centred at (10, 5), shaded and with its rules in the list; the cut leaves a hexagonal pocket; the tree has no new part and the parts list no nut; adding the shape was one undo step; before the sketch was finished the details still had M3 and Top.
