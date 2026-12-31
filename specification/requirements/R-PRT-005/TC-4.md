---
id: TC-4
title: The quantity follows the assembly
verifies: [C4, C7]
---

**Runner.** GoogleTest (core) and Qt Test (shell)

**Given** a printed foot placed four times, and a printed part that is not placed.

**When** the slots are read, a quantity of 6 is chosen for the foot, and another foot is placed.

**Then** the foot counts four times and the other part once; after the choice the foot counts 6 times, and the panel says how many Assembly needs.
