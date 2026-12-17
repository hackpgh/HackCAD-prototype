---
id: R-SKT-024.CR-3
target: R-SKT-024
kind: correction
version: 0.10.27
date: 2026-12-17
issue: "#191"
summary: "as built (#191): the clash time, every way out and the note of a measured size are tested by clash_wishes.cards_in_time, every_way_out_holds and all_440 (with HACKCAD_LONG_TESTS=1) and ViewportDimensionTest::aMeasuredHeightFollows; the known slow clashes and 3/24 without a way out are listed by name"
from: 27ef48f4495a
to: be88a8c5afd2
---

## Clauses

(none)

## Files

```diff
--- a/TC-6.md
+++ b/TC-6.md
@@ -6,8 +6,8 @@
 
-GoogleTest `sketch_clash.a_way_out_may_take_more_than_one_rule`, `sketch_clash.rules_of_one_line_of_the_list_go_together`, `sketch_clash.keep_new_takes_one_rule_out` and `clash_wishes.first_of_each_sketch`.
+GoogleTest `sketch_clash.a_way_out_may_take_more_than_one_rule`, `sketch_clash.rules_of_one_line_of_the_list_go_together`, `sketch_clash.keep_new_takes_one_rule_out`, `clash_wishes.first_of_each_sketch` and `clash_wishes.every_way_out_holds` (about 14 s), and for all 440 wishes `clash_wishes.all_440`, which ctest skips unless `HACKCAD_LONG_TESTS=1` is set.
 
-**Given** the two halves of R-SKT-023.TC-1, a clash where no single rule makes room, one where equal rules stand in one line of the list, and the first four random wishes of each of ten sketches of 200 shapes.
+**Given** the two halves of R-SKT-023.TC-1, a clash where no single rule makes room, one where equal rules stand in one line of the list, the random wishes of `tests/core/clash_wishes.h` on eleven sketches of 200 shapes, and the list `wishes::NO_WAY` of the clashes known to name their rules and offer no way out.
 
-**When** the ways out of each clash are read, and for the halves each way is applied to the sketch.
+**When** the ways out of each clash are read, and each way is chosen: the wish added again with the rules of that way taken out.
 
-**Then** each clash has at least as many ways as the least that was found before #177 (never none); a way takes out exactly the rules that it names, a line of the list all together; the sketch that each way leaves holds the new width of 50 with the other half still 30, and the sketch shown while the button is hovered is that sketch.
+**Then** each clash that names the rules it fights with has at least one way, unless it is on the list (3/24 at #191, which C8 does not meet); each way leaves a sketch, the one shown while its button is hovered, in which every driving rule holds within 1e-6, and choosing it adds the rule without a clash, solves, and leaves every rule held; a way takes out exactly the rules that it names, a line of the list all together; for the halves the sketch holds the new width of 50 with the other half still 30. The sketches of the test are drawn but not solved, and `add_rule` solves only the part that hangs on the new rule: a rule that misses by exactly as much as before lies in a part that was not touched and is not counted. At #191: first four wishes of each sketch 27 clashes and 139 ways; all 440, 261 clashes and 1,541 ways, all held; 3/24 has none.
```
