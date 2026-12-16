---
id: TC-6
title: Repair card
verifies: [C9, C10]
---

Qt Test `viewport_repair_test`, with a sketch and a projected edge; the steps below follow with the first step type that takes edges.

**Given** the part of TC-3 with a lost edge, and a second part where no candidate reaches 0.40.

**When** Fix is clicked on the red step, "Use this one" is clicked; in the second part Fix is clicked.

**Then** during picking the fillet and later steps are not drawn, faces do not highlight, and the candidate has an amber outline. After the click the step is built, its red mark is gone and the card closes. The second card reads "Nothing similar was found · click an edge in the model" and has no "Use this one".
