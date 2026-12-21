---
id: TC-2
title: A sketch on a face
verifies: [C1, C2, C3]
---

Framework: Qt Test.

**Given** a sketch open on the top face of a box 20 mm above the Top plane.

**When** the layers are read.

**Then** the sketch's x is red and its y green through the face's centroid, and no line of the project's origin is drawn, as none lies in the plane.
