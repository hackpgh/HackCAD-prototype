---
id: TC-6
title: Every way out is solved
verifies: [C8, C2]
---

GoogleTest `sketch_clash.a_way_out_may_take_more_than_one_rule`, `sketch_clash.rules_of_one_line_of_the_list_go_together`, `sketch_clash.keep_new_takes_one_rule_out`, `clash_wishes.first_of_each_sketch`, `clash_wishes.every_way_out_holds` (about 14 s) and `clash_wishes.a_side_too_short_has_a_way_out` (about 5 s), and for all 440 wishes `clash_wishes.all_440`, which ctest skips unless `HACKCAD_LONG_TESTS=1` is set.

**Given** the two halves of R-SKT-023.TC-1, a clash where no single rule makes room, one where equal rules stand in one line of the list, the random wishes of `tests/core/clash_wishes.h` on eleven sketches of 200 shapes, the list `wishes::NO_WAY` of the clashes known to name their rules and offer no way out (empty since #220), and wish 24 of sketch 3, which makes the 28.3 mm side of a triangle 2 mm long beside sides of 30 and 22.4 mm.

**When** the ways out of each clash are read, and each way is chosen: the wish added again with the rules of that way taken out.

**Then** each clash that names the rules it fights with has at least one way, unless it is on the list; each way leaves a sketch, the one shown while its button is hovered, in which every driving rule holds within 1e-6, and choosing it adds the rule without a clash, solves, and leaves every rule held; a way takes out exactly the rules that it names, a line of the list all together; for the halves the sketch holds the new width of 50 with the other half still 30. The sketches of the test are drawn but not solved, and `add_rule` solves only the part that hangs on the new rule: a rule that misses by exactly as much as before lies in a part that was not touched and is not counted. 3/24 offers taking out the 22.4 mm side first, then the 30 mm side, and the card has the first of them at once with more to come. At #220: first four wishes of each sketch 27 clashes and 139 ways; all 440, 261 clashes and 1,543 ways, all held (1,541 at #191, when 3/24 had none).
