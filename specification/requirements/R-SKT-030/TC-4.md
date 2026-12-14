---
id: TC-4
title: An ordinary rectangle
verifies: [C2]
---

Framework: GoogleTest.

**Given** a 40 × 20 rectangle in the middle of a 200 × 100 face.

**When** D, the face's left edge and the rectangle's left edge are clicked.

**Then** the distance is measured to the rectangle's left edge, not to its centre line.
