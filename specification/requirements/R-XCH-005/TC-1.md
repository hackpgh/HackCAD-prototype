---
id: TC-1
title: Plates
verifies: [C1, C2]
---

GoogleTest, core.

**Given** four 20 mm cubes, two on plate 1 at (50, 50) and (100, 50) and two on plate 2 at the same places; and the same cubes without plates.
**When** both are exported for each slicer.
**Then** for Bambu Studio there is one file with two plates of two objects at those positions; for PrusaSlicer two files of two objects; and without plates the four cubes do not overlap.
