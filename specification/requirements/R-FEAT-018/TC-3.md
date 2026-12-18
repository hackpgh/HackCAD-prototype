---
id: TC-3
title: Circles
verifies: [C1, C5]
---

GoogleTest.

**Given** a Ø6 hole 69.85 mm from an axis.

**When** it is repeated 4 times over 360°, 4 times over 90°, and 5 times along a 100 mm line as a path.

**Then** the angles are 0, 90, 180, 270°, then 0, 30, 60, 90°; on the path the holes are 25 mm apart.

Test: `pattern_test` `around_an_axis_and_along_a_path`.
