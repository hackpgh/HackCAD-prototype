---
id: TC-1
title: Toaster top
verifies: [C1, C2]
---

GoogleTest.

**Given** the 90 × 60 × 70 mm body with 8 mm vertical corners.

**When** the top loop is rounded with 12 mm with Smooth blend; then with Standard.

**Then** there are four corner patches; at 20 points on each border the normals differ by less than 0.5°; the solid is closed. With Standard the result is closed or reports the failing corner.

Test: `fillet_test` `fillet.a_smooth_blend_fills_each_corner_with_one_patch`.
