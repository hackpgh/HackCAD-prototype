---
id: TC-6
title: Typed places
verifies: [C9, C10]
---

**Runner.** GoogleTest (core)

**Given** the router table with its turned setup.

**When** a pin is typed outside the blank, too near to its edge, too near to the part, into the part, and with another diameter than the other pin.

**Then** only the pin in the part is taken, with a note that its hole stays there; every other one is refused with the reason.
