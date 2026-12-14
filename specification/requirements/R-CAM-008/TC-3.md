---
id: TC-3
title: Nothing changes without a click
verifies: [C6, C9]
---

**Runner.** GoogleTest (core)

**Given** the job from TC-1 with a clean simulation of its other operations.

**When** the job is saved, reopened and regenerated, and then the substitute is accepted.

**Then** the state is unchanged until the acceptance; afterwards the warning is gone and the simulation is out of date.
