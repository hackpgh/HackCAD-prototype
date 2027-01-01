---
id: TC-7
title: A typed weight
verifies: [C13]
---

**Runner.** GoogleTest (core)

**Given** a panel with a typed weight of 15 lb on a mechanism for 14 to 22 lb.

**When** the panel is made shorter.

**Then** the result is no longer green, and the text says that the panel has changed since it was weighed.
