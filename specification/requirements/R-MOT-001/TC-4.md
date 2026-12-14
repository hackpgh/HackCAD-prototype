---
id: TC-4
title: Refused and incomplete
verifies: [C5, C9]
---

**Runner.** GoogleTest (core)

**Given** a slider driven by a belt.

**When** a lead screw is linked to the same slider, and then the motor's joint is deleted.

**Then** the first is refused, naming the belt; the belt is then marked as incomplete, and the slider moves freely.
