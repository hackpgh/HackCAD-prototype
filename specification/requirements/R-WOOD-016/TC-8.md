---
id: TC-8
title: Quantities follow the assembly
verifies: [C10, C11]
---

**Runner.** GoogleTest (core)

**Given** a leg placed four times, a mirrored copy among them, and a drawn part that is not placed.

**When** the cut list is read, before and after the placing.

**Then** the leg has the quantity 1 before and 4 after, and the part that is not placed is named and has no row.
