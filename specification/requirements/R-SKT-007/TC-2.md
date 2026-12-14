---
id: TC-2
title: The cabinet strip
verifies: [C3, C4, C7]
---

Framework: Qt Test.

**Given** a cabinet whose top has a 533 × 51 mm front strip, seen from the right and slightly above.

**When** the strip is clicked and S is pressed; Esc is pressed; then S again, and Right plane is clicked.

**Then** the pop-over lists Right plane first and Use this face anyway last; after Esc the project has no sketch; after the second time the sketch lies on a plane with normal (1,0,0) through the clicked point.
