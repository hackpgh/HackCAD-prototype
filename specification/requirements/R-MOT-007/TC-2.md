---
id: TC-2
title: Clear by default
verifies: [C3, C4]
---

**Runner.** GoogleTest (core)

**Given** the rail with V-wheels 25 mm out from its centre.

**When** the motor is snapped without changing the offsets.

**Then** no point of the motor or pulley is nearer than 2 mm to the rail or the wheels.
