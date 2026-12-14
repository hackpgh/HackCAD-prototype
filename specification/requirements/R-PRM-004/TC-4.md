---
id: TC-4
title: The question
verifies: [C2, C3, C7]
---

Framework: Qt Test.

**Given** wall with ten uses, spare with none, and an angle parameter tilt.

**When** Delete is chosen on spare, and then on wall; the list of places is opened and its first entry clicked.

**Then** spare disappears without a question; for wall the question reads "wall is used in 10 places. What should replace it?", its value is preselected, tilt is not offered, and the first use is highlighted.
