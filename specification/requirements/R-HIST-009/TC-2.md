---
id: TC-2
title: Suppress and switch on
verifies: [C3]
---

GoogleTest.

**Given** the part of TC-1 with volume V0.

**When** Shell 4 is suppressed and switched on; then Extrude 1 is suppressed.

**Then** the volume is V0 again after the first pair. After the last, Fillet 2 is failed with "Extrude 1 is suppressed", and its settings are unchanged.
