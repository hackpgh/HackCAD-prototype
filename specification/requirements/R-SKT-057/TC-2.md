---
id: TC-2
title: The reference tools still pick
verifies: [C3, C4]
---

Framework: Qt Test.

**Given** the sketch of TC-1.

**When** Project is switched on, an edge and a face of the second box are hovered and clicked, and Esc ends the tool; then the same edge is clicked; the same is done with Pick a new source for a projected edge that lost its source.

**Then** with the tool on the edge and the face light up and their edges are projected; after Esc nothing lights up and the click selects nothing; Pick a new source takes the clicked edge, and then the model cannot be picked either.
