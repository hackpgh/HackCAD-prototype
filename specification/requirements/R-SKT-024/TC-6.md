---
id: TC-6
title: Every way out is solved
verifies: [C8, C2]
---

GoogleTest `sketch_clash.a_way_out_may_take_more_than_one_rule`, `sketch_clash.rules_of_one_line_of_the_list_go_together`, `sketch_clash.keep_new_takes_one_rule_out`, `clash_wishes.first_of_each_sketch` and `clash_wishes.every_way_out_holds` (about 14 s), and for all 440 wishes `clash_wishes.all_440`, which ctest skips unless `HACKCAD_LONG_TESTS=1` is set.

**Given** the two halves of R-SKT-023.TC-1, a clash where no single rule makes room, one where equal rules stand in one line of the list, the random wishes of `tests/core/clash_wishes.h` on eleven sketches of 200 shapes, and the list `wishes::NO_WAY` of the clashes known to name their rules and offer no way out.

**When** the ways out of each clash are read, and each way is chosen: the wish added again with the rules of that way taken out.

**Then** each clash that names the rules it fights with has at least one way, unless it is on the list (3/24 at #191, which C8 does not meet); each way leaves a sketch, the one shown while its button is hovered, in which every driving rule holds within 1e-6, and choosing it adds the rule without a clash, solves, and leaves every rule held; a way takes out exactly the rules that it names, a line of the list all together; for the halves the sketch holds the new width of 50 with the other half still 30. The sketches of the test are drawn but not solved, and `add_rule` solves only the part that hangs on the new rule: a rule that misses by exactly as much as before lies in a part that was not touched and is not counted. At #191: first four wishes of each sketch 27 clashes and 139 ways; all 440, 261 clashes and 1,541 ways, all held; 3/24 has none.
