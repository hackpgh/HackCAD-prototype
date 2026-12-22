---
id: TC-3
title: Fast and offline
verifies: [C4, C7]
---

GoogleTest. The library code opens no connection, so the network is not switched off.

**Given** a library of 5,000 generated parts.

**When** 100 searches are made.

**Then** each is answered within 50 ms, and the built-in library is complete.
