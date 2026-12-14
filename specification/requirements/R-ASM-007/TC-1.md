---
id: TC-1
title: The N20 motor
verifies: [C1, C2]
---

**Runner.** GoogleTest (core)

**Given** an N20 motor inserted as Part + mount into Body right.

**When** the history is read, the step is turned off and on again.

**Then** one step "Motor mount" holds the shaft hole and the clip; when it is off the body's volume equals the volume before, and the motor is still there.
