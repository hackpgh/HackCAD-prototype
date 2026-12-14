---
id: TC-1
title: The slide motor
verifies: [C1, C2, C3, C4, C5]
---

**Runner.** Qt Test (shell)

**Given** the 600 mm 2040 rail along X from 0, and a NEMA 17 with Add pulley GT2 20T on.

**When** it is dropped at the left end, Back is chosen, and the offsets are set to 32 and 64 mm.

**Then** the shaft is upright at (-32, 64) with the pulley on it, and choosing Front mirrors it to (-32, -64).
