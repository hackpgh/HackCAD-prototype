---
id: TC-1
title: Direct and through a chain
verifies: [C1, C2, C3]
---

Framework: Qt Test.

**Given** part Plate with Sketch 1 and Extrude 1, Sketch 4 on a face of Extrude 1, and a part Cover whose sketch is projected from Sketch 4.

**When** the history of Plate is rolled back to Sketch 1, before Extrude 1, and the Sketches panel is opened.

**Then** Sketch 4 and Cover's sketch are grey for Linked, each with a reason that names its chain; Copy is enabled for both.
