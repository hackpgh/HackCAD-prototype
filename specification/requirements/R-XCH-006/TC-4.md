---
id: TC-4
title: Damaged geometry in a project
verifies: [C8]
---

GoogleTest, core, with the project opened and rebuilt in a process of its own, so that a crash fails only this test.

**Given** a project with a body from a STEP file, whose kept geometry is replaced by a damaged one with a fitting checksum: cut off, empty, with counts of thousands of millions, a face on a surface that is not there, a surface inside itself 400,000 times, an edge that goes round a circle without end, a corner far from its edges.
**When** each project is opened and rebuilt, and 150 random changes are made to the text of each of five shapes and read.
**Then** no process crashes or runs on without end, the "Import" step says that it cannot be read, and undamaged shapes come back as they were.

Test: `kept_shape_test` `a_damaged_import_with_a_right_checksum_says_so`, `no_damage_ends_the_program`, `comes_back_as_it_was`.
