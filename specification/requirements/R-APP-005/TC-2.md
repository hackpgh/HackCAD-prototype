---
id: TC-2
title: Numbers survive, in any language
verifies: [C2]
---

GoogleTest, core.

**Given** parameters with the values 0.1, 1/3, 25.4 × 23/32 and 1e-9, with the process locale set to de_DE.
**When** the document is saved and reopened.
**Then** each value is bit-identical, and the file contains `0.1` and no `0,1`.
