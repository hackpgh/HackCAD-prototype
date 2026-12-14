---
id: TC-2
title: Suppressed steps and other parts
verifies: [C4, C5]
---

GoogleTest.

**Given** the part of TC-1 and a second part B with one extrude, in one document.

**When** Shell 3 is suppressed and the document is evaluated.

**Then** the final shape has the key of Fillet 2, its volume equals the volume after Fillet 2, and no step of B is evaluated.
