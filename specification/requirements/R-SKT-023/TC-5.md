---
id: TC-5
title: Time of the clashes of the test sketches
verifies: [C8]
---

GoogleTest `clash_wishes.cards_in_time` (about 5 s), `clash_wishes.first_of_each_sketch` and `clash_wishes.slowest_before` (about 6 s), and for all 440 wishes `clash_wishes.all_440` (about 150 s in a release build), which ctest skips unless `HACKCAD_LONG_TESTS=1` is set; the program `sketch_clash_wishes` prints the same for each wish as a table.

**Given** the wishes of `tests/core/clash_wishes.h`: 40 random rules or sizes for each of 11 sketches of 200 shapes, from the generator SplitMix64 with fixed seeds, the same on every system, and the list of the clashes known to be slow, `wishes::SLOW`: the 8 whose card took more than 0.5 s at #191, by sketch and wish (10/14, 3/24, 2/33, 10/0, 2/9, 0/7, 1/32, 3/22).

**When** each wish is added with `add_rule`, asked for the first way out only, and the time to the card is taken.

**Then** in an optimised build (not judged in a slow one) the cards take less than 0.2 s on average, and no card that is not on the list takes more than 1 s; each one on the list is printed with its time now and at #191, and one under 0.5 s is printed as one that may leave the list. Of the first four wishes of each sketch (27 clashes, among them 10/0) the mean was 68 ms; of all 440 (261 clashes) 83 ms, the slowest 10/14 with 4.7 s, the one clash over 3 s: that is the part of C8 that is not met. The first four wishes of each of ten sketches also answer in under 3 s each with at most 1,000 solves each and no fewer ways out than before #177; the slowest wish of before #177 gives at least 7 ways in under 5 s; the program checks that the ways found apart are the same as those found at once.
