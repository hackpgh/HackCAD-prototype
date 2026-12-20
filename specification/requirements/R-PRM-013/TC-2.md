---
id: TC-2
title: SRC-25, step 11
verifies: [C2, C3, C4, C5]
---

Framework: Qt Test.

**Given** the bin with its magnet pattern.

**When** Only when is chosen on the pattern and magnets = no is picked, and then magnets = yes; OK; magnets is set to no (edit_parameter, the command of the Parameters panel); the step is hovered.

**Then** the preview loses the holes and gets them back; afterwards the step is grey in its place, and the hover text is "Off: only when magnets = yes", in the history and in the model tree.
