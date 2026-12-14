---
id: TC-2
title: Edges of the ranges
verifies: [C2, C7]
---

GoogleTest.

**Given** H7,
**when** 18, 18.001, 30, 120, 120.5 and 0 mm are looked up, and the code H6,
**then** the upper deviations are 18, 21 and 21 µm, 120 is accepted, 120.5 and 0 are refused with "Fits cover … up to 120 mm", and H6 is refused with the list of hole codes.
