---
id: TC-4
title: Limits, misses and skipped copies
verifies: [C2, C7, C8]
---

GoogleTest.

**Given** a 100 mm long plate with a hole 10 mm from its end.

**When** the hole is repeated 6 times at 20 mm; copy 3 is switched off; then the count becomes 2.5, −1 and 1,001.

**Then** five holes are made and the step says "1 copy does not touch the part."; then four, with the others in place; the last three counts give code bad_count.

Test: `pattern_test` `copies_that_miss_or_are_skipped`.
