---
id: TC-3
title: It no longer fits
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** the same body.

**When** the motor is moved so that the clip lies outside the wall.

**Then** the step is marked as failed with the reason, and the body is solid there.
