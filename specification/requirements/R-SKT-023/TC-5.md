---
id: TC-5
title: Time of the clashes of the test sketches
verifies: [C8]
---

GoogleTest `clash_wishes.first_of_each_sketch` and `clash_wishes.slowest_before` (about 7 s in ctest), and for all 440 wishes the program `sketch_clash_wishes`, which is not run by ctest and takes about 70 s.

**Given** the wishes of `tests/core/clash_wishes.h`: 40 random rules or sizes for each of 11 sketches of 200 shapes, from the generator SplitMix64 with fixed seeds, the same on every system.

**When** each wish is added with `add_rule`.

**Then** the first four wishes of each of ten sketches answer in under 3 s each (not checked in a slow build), with at most 1,000 solves each and no fewer ways out than before #177; the slowest wish of before #177 gives at least 7 ways in under 5 s. The program prints, for all 440, the time to the card with its first way and the time of the whole search, and checks that the ways found apart are the same as those found at once; at the last run (#177) the first way took 83 ms on average, 8 clashes over 0.5 s and one more than 3 s (4.7 s), and none differed. That one is the part of C8 that is not met.
