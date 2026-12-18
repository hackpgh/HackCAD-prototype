---
id: TC-2
title: Modelled
verifies: [C3, C4]
---

GoogleTest.

**Given** a Ø8 shaft of 20 mm with an M8 × 1.25 thread and printer.clear = 0.25, and an M20 × 2.5 nut thread of 16 mm.

**When** both are modelled.

**Then** both solids are closed and valid; on a section the crests are 1.25 mm apart (± 0.005) and the flanks have moved by 0.125 mm.

Test: `thread_test` `a_modelled_shaft_and_nut_are_closed_valid_and_measure_right` and `refuses_pitches_and_lengths_beyond_its_limits`; in a hole, `hole_test` `thread_modelled`.
