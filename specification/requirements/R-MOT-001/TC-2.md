---
id: TC-2
title: Two lead screws
verifies: [C4, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a gantry on a slider from 0 to 400 mm with two 8 mm screws driven together.

**When** the motor is turned by 60 turns.

**Then** the gantry stops at 400 mm, and both screws stop at 50 turns.
