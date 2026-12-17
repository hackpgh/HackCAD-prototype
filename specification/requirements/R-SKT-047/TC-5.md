---
id: TC-5
title: The label, also for a lost face
verifies: [C6, C9]
---

Framework: Qt Test.

**Given** Sketch 2 of TC-1, and a Sketch 5 whose face was removed by a later change.

**When** each is selected in turn.

**Then** Sketch 2's label names it and its face as the model tree names that face, such as "Sketch 2 · on Right face of Extrude 1", beside the rectangle's corner nearest the bottom of the view; Sketch 5 is drawn where its face was, labelled "Sketch 5 · lost its face".
