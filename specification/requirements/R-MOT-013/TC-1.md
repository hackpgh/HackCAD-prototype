---
id: TC-1
title: Two wings
verifies: [C1, C3, C5]
---

**Runner.** GoogleTest (core)

**Given** the wing mechanism, with three bars, four joints and a dual-shaft motor.

**When** it is mirrored about the Right plane and run for one turn.

**Then** there are three more bodies, four more joints and no second motor, and at every step both rockers are mirror images within 0.001 degrees.
