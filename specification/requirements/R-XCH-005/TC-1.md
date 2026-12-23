---
id: TC-1
title: Plates
verifies: [C1, C2, C7]
---

GoogleTest, core.

**Given** four 20 mm cubes, two on plate 1 at (50, 50) and (100, 50) and two on plate 2 at the same places; and the same cubes without plates.
**When** both are exported for each slicer; then one cube is made taller and they are exported again.
**Then** for Bambu Studio there is one file with two plates of two objects at those positions; for PrusaSlicer two files of two objects; without plates the four cubes do not overlap; and after the change there is one file with the cubes side by side and a note that the plates are out of date.
