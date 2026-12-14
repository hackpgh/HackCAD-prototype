---
id: TC-2
title: The camera faces the plane
verifies: [C2, C3]
---

Framework: Qt Test.

**Given** a box with its front face selected.

**When** S is pressed, first normally and then with the reduced-motion setting on.

**Then** the view direction is opposite to the face's normal and screen-right equals the sketch's X axis within 400 ms; with reduced motion this holds in the next frame; the grid item is visible in mm.
