---
id: TC-3
title: Copy into sketch
verifies: [C7]
---

Framework: GoogleTest.

**Given** the display rectangle constrained to the window.

**When** Copy into sketch is chosen for the window's top edge only, and then for the whole reference.

**Then** the first time one ordinary line is added; the second time there are four ordinary lines, the reference is gone, and the rectangle is still centred on them.
