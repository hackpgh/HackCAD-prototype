---
id: TC-3
title: Rapid through stock
verifies: [C4]
---

**Runner.** GoogleTest (core)

**Given** a move at rapid from one pocket to the next at Z -2 mm with stock between them, and the same move at Z +5 mm.

**When** both are simulated.

**Then** the first is reported with its move number; the second is not.
