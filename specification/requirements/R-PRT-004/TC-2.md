---
id: TC-2
title: Fewer slots lose nothing
verifies: [C4, C7]
---

GoogleTest.

**Given** a body in slot 3 on the Bambu P1S + AMS,
**when** the Prusa MK4 is chosen, the document is saved and reopened, and the P1S is chosen again,
**then** the body is reported "slot 3 is not on this printer" while the MK4 is chosen, and has slot 3 without a message at the end.
