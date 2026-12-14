---
id: TC-2
title: Order
verifies: [C2, C3, C7]
---

**Runner.** GoogleTest (core)

**Given** a cabinet joined in the order sides, back, and a drawer sub-assembly.

**When** the build order is read.

**Then** it lists sides, back and drawer as three steps, and opening the drawer adds its parts.
