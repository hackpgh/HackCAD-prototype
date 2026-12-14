---
id: TC-3
title: Drawers and envelope
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** three drawers on sliders up to 22 in, a travel envelope, and a pod 1.4 in from it.

**When** the check is run as shown and with all open, with reference bodies on and off.

**Then** no overlaps are reported, the 1.4 in gap is found only with them on, and a post placed in a drawer's path is reported only when all are open.
