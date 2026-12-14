---
id: TC-3
title: Too far inward
verifies: [C4]
---

Framework: GoogleTest.

**Given** a 40 × 20 rectangle with one 3 × 3 notch.

**When** it is offset by −2, and then by −10.

**Then** the first gives a closed outline; the second is refused with a largest distance below 10 that itself works when tried.
