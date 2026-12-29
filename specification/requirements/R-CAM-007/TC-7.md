---
id: TC-7
title: A circuit board does not get the numbers of plywood
verifies: [C7, C16]
---

**Runner.** GoogleTest (core)

**Given** a project whose stock is plywood, with a circuit board drawn in it, and a job with that board as its part.

**When** the material of the job is read, and the numbers of the starter set for it.

**Then** the material is circuit board, not plywood, and no bit of the starter set has a chip load for it.
