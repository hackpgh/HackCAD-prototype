---
id: TC-3
title: Holes of a rail
verifies: [C6]
---

GoogleTest.

**Given** an MGN9 rail as Footprint on a plate, whose holes are 20 mm apart.

**When** its length is set to 10, 34, 35, 100, 300 and 1,000 mm.

**Then** rail and plate have 1, 1, 2, 5, 15 and 50 holes, and the first and the last are equally far from the ends.
