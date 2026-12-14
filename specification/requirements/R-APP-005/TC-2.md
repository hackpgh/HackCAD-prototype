---
id: TC-2
title: Numbers survive, in any language
verifies: [C2]
---

GoogleTest, core.

**Given** a list of numbers, kept as an unknown field because there are no parameters yet, with the values 0.1, 1/3, 25.4 × 23/32 and 1e-9, and an extrude with the first two as sizes, with the process locale set to de_DE.
**When** the document is saved and reopened.
**Then** each value is bit-identical, and the file contains `0.1` and no `0,1`.
