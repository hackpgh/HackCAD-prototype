---
id: TC-4
title: A damaged independent copy
verifies: [C7]
---

GoogleTest, core, with the project opened and rebuilt in a process of its own.

**Given** a plate with a hole and its mirror copy with Keep linked off, whose kept shape is cut off, altered or oversized as in R-XCH-006 TC-4, or whose list of face names is missing.
**When** each project is opened and rebuilt.
**Then** the process does not crash, the plate is built, and the mirror says that its kept shape, or the names of its faces, cannot be read.

Test: `kept_shape_test` `a_damaged_mirror_copy_says_so`, `a_copy_without_the_names_of_its_faces_says_so`. The refusal of C8 has no test: no shape is known that the app builds and cannot read back.
