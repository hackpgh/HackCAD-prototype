---
id: TC-3
title: Fast and offline
verifies: [C4, C7]
---

GoogleTest on the hardware-floor runner, with the network switched off.

**Given** a library of 5,000 generated parts.

**When** 100 searches are made.

**Then** each is answered within 50 ms, and the built-in library is complete.
