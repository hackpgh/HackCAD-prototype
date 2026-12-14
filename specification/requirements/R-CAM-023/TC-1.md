---
id: TC-1
title: Missing, cancelled and old simulations
verifies: [C1]
---

**Runner.** GoogleTest (core)

**Given** a job that was never simulated, one cancelled at 90%, and one whose stock was made 1 mm thicker after a pass.

**When** each is posted.

**Then** each is refused with "simulate again", and the folder is unchanged.
