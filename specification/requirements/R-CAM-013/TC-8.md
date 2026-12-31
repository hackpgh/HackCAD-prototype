---
id: TC-8
title: A tap needs a hole
verifies: [C11]
---

**Runner.** GoogleTest (core)

**Given** a tapped hole on a machine that can tap.

**When** the tap is the only operation, and then a drilling operation is put before it.

**Then** the first is refused with the reason that no hole is drilled, and the second has a path.
