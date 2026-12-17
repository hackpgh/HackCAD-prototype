---
id: TC-6
title: Every way out is solved
verifies: [C8, C2]
---

GoogleTest `sketch_clash.a_way_out_may_take_more_than_one_rule`, `sketch_clash.rules_of_one_line_of_the_list_go_together`, `sketch_clash.keep_new_takes_one_rule_out` and `clash_wishes.first_of_each_sketch`.

**Given** the two halves of R-SKT-023.TC-1, a clash where no single rule makes room, one where equal rules stand in one line of the list, and the first four random wishes of each of ten sketches of 200 shapes.

**When** the ways out of each clash are read, and for the halves each way is applied to the sketch.

**Then** each clash has at least as many ways as the least that was found before #177 (never none); a way takes out exactly the rules that it names, a line of the list all together; the sketch that each way leaves holds the new width of 50 with the other half still 30, and the sketch shown while the button is hovered is that sketch.
