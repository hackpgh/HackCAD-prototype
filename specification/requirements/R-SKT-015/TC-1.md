---
id: TC-1
title: In and out
verifies: [C1, C4, C5, C6]
---

Framework: Qt Test.

**Given** a box, with the camera in the isometric view.

**When** the top face is clicked, S is pressed, a circle is drawn, and Finish sketch is clicked.

**Then** in the sketch the toolbar's last button is `finishSketch`; afterwards the Model toolbar is back and the camera matches the isometric view within 1e-3.
