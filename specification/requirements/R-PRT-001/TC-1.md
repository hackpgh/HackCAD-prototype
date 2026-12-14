---
id: TC-1
title: The shipped profiles have the right numbers
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** the profiles shipped with the app,
**when** they are loaded,
**then** there are two; "Prusa MK4" has build volume 250 × 210 × 220, nozzle 0.4, 1 slot; "Bambu P1S + AMS" has 256 × 256 × 256, nozzle 0.4, 4 slots; and every number has a non-empty source.
