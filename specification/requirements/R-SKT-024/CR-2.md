---
id: R-SKT-024.CR-2
target: R-SKT-024
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 75a912d43a23
to: 27ef48f4495a
---

## Clauses

@ meta.source
- [F-SKT-5.C2, F-SKT-5.AC2, F-SKT-5.AC4]
+ [F-SKT-5.C2, F-SKT-5.AC2, F-SKT-5.AC4, F-SKT-5.AC6, F-SKT-5.AC7]
@ C8 insert after C7
+ A-SOLV-1 MUST solve the sketch that each way out would leave before the card offers it, so that no rule is left unmet when it is chosen, and MUST find at least one way for each clash that it explains.

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: Every way out is solved
+verifies: [C8, C2]
+---
+
+GoogleTest `sketch_clash.a_way_out_may_take_more_than_one_rule`, `sketch_clash.rules_of_one_line_of_the_list_go_together`, `sketch_clash.keep_new_takes_one_rule_out` and `clash_wishes.first_of_each_sketch`.
+
+**Given** the two halves of R-SKT-023.TC-1, a clash where no single rule makes room, one where equal rules stand in one line of the list, and the first four random wishes of each of ten sketches of 200 shapes.
+
+**When** the ways out of each clash are read, and for the halves each way is applied to the sketch.
+
+**Then** each clash has at least as many ways as the least that was found before #177 (never none); a way takes out exactly the rules that it names, a line of the list all together; the sketch that each way leaves holds the new width of 50 with the other half still 30, and the sketch shown while the button is hovered is that sketch.
--- a/prose.md
+++ b/prose.md
@@ -7,2 +7,4 @@
 Hovering a button previews the result. The choice is one undo step, back to the sketch before the clash.
+
+Every way is solved before it is offered, so a way that is chosen cannot fail. Each clash offers at least one way, and at most 12 ways are tried; the others stay behind "Remove another rule instead". Where one way needs several rules to go, the button names every one of them.
 
@@ -17 +19,2 @@
 - TC-5 (Qt Test): No reference for a rule without a number.
+- TC-6 (GoogleTest): Every way out is solved.
```
