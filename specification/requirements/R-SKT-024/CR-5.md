---
id: R-SKT-024.CR-5
target: R-SKT-024
kind: correction
version: 0.12.6
date: 2026-12-18
issue: "#220"
summary: "as built (#220): a clash that names its rules and finds no way out tries each rule alone again with the patient solver; 3/24 offers two ways and wishes::NO_WAY is empty"
from: 47eaaa0b872a
to: 652950de9274
---

## Clauses

(none)

## Files

```diff
--- a/TC-6.md
+++ b/TC-6.md
@@ -6,5 +6,5 @@
 
-GoogleTest `sketch_clash.a_way_out_may_take_more_than_one_rule`, `sketch_clash.rules_of_one_line_of_the_list_go_together`, `sketch_clash.keep_new_takes_one_rule_out`, `clash_wishes.first_of_each_sketch` and `clash_wishes.every_way_out_holds` (about 14 s), and for all 440 wishes `clash_wishes.all_440`, which ctest skips unless `HACKCAD_LONG_TESTS=1` is set.
+GoogleTest `sketch_clash.a_way_out_may_take_more_than_one_rule`, `sketch_clash.rules_of_one_line_of_the_list_go_together`, `sketch_clash.keep_new_takes_one_rule_out`, `clash_wishes.first_of_each_sketch`, `clash_wishes.every_way_out_holds` (about 14 s) and `clash_wishes.a_side_too_short_has_a_way_out` (about 5 s), and for all 440 wishes `clash_wishes.all_440`, which ctest skips unless `HACKCAD_LONG_TESTS=1` is set.
 
-**Given** the two halves of R-SKT-023.TC-1, a clash where no single rule makes room, one where equal rules stand in one line of the list, the random wishes of `tests/core/clash_wishes.h` on eleven sketches of 200 shapes, and the list `wishes::NO_WAY` of the clashes known to name their rules and offer no way out.
+**Given** the two halves of R-SKT-023.TC-1, a clash where no single rule makes room, one where equal rules stand in one line of the list, the random wishes of `tests/core/clash_wishes.h` on eleven sketches of 200 shapes, the list `wishes::NO_WAY` of the clashes known to name their rules and offer no way out (empty since #220), and wish 24 of sketch 3, which makes the 28.3 mm side of a triangle 2 mm long beside sides of 30 and 22.4 mm.
 
@@ -12,2 +12,2 @@
 
-**Then** each clash that names the rules it fights with has at least one way, unless it is on the list (3/24 at #191, which C8 does not meet); each way leaves a sketch, the one shown while its button is hovered, in which every driving rule holds within 1e-6, and choosing it adds the rule without a clash, solves, and leaves every rule held; a way takes out exactly the rules that it names, a line of the list all together; for the halves the sketch holds the new width of 50 with the other half still 30. The sketches of the test are drawn but not solved, and `add_rule` solves only the part that hangs on the new rule: a rule that misses by exactly as much as before lies in a part that was not touched and is not counted. At #191: first four wishes of each sketch 27 clashes and 139 ways; all 440, 261 clashes and 1,541 ways, all held; 3/24 has none.
+**Then** each clash that names the rules it fights with has at least one way, unless it is on the list; each way leaves a sketch, the one shown while its button is hovered, in which every driving rule holds within 1e-6, and choosing it adds the rule without a clash, solves, and leaves every rule held; a way takes out exactly the rules that it names, a line of the list all together; for the halves the sketch holds the new width of 50 with the other half still 30. The sketches of the test are drawn but not solved, and `add_rule` solves only the part that hangs on the new rule: a rule that misses by exactly as much as before lies in a part that was not touched and is not counted. 3/24 offers taking out the 22.4 mm side first, then the 30 mm side, and the card has the first of them at once with more to come. At #220: first four wishes of each sketch 27 clashes and 139 ways; all 440, 261 clashes and 1,543 ways, all held (1,541 at #191, when 3/24 had none).
--- a/prose.md
+++ b/prose.md
@@ -10,3 +10,3 @@
 
-**Known gap (#220).** One clash of the test sketches, number 24 of sketch 3, names two rules and offers no way out, against the last sentence of C8; it is listed in `wishes::NO_WAY` in the tests and printed by them.
+**A way that has to move far (#220).** Where a rule going would let a large part of the sketch move far, such as a side of a triangle made shorter than the other two allow, with a chain of shapes behind it, the quick look does not find that it then holds. When no way out is found at all, each rule is therefore tried again alone with the patient solver, so that every clash that names its rules still offers one.
 
```
