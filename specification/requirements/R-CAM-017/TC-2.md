---
id: TC-2
title: A pin off the axis
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** the same job.

**When** pin 1 is moved to y = 7.0 in.

**Then** the check reports pin 1 landing 1.0 in from its hole, and posting is refused for that reason.
