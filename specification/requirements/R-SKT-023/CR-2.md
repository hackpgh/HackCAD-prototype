---
id: R-SKT-023.CR-2
target: R-SKT-023
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 12c6add6f96d
to: 3990ce5fe4c8
---

## Clauses

@ meta.source
- [F-SKT-5.C1, F-SKT-5.C3, F-SKT-5.AC1]
+ [F-SKT-5.C1, F-SKT-5.C3, F-SKT-5.C5, F-SKT-5.AC1, F-SKT-5.AC5]
@ C4 edit
~ A-DOC-1 MUST keep the sketch's geometry and constraints unchanged, and [-hold -]the new constraint [-as-]{+MUST+} [-pending,-]{+NOT be in the document,+} until a choice is made.
@ C8 insert after C7
+ A-SOLV-1 SHOULD have found the sentence, the rules and the ways out of a clash within 3 s, and within 0.2 s on average, for the clashes of the test sketches of 200 shapes; A-UI-1 shows the card when they are found.
@ C9 insert after C8
+ A-UI-1 MUST hold the new constraint, and show it as a waiting row in the list of rules, until a choice is made.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Time of the clashes of the test sketches
+verifies: [C8]
+---
+
+GoogleTest `clash_wishes.first_of_each_sketch` and `clash_wishes.slowest_before` (about 7 s in ctest), and for all 440 wishes the program `sketch_clash_wishes`, which is not run by ctest and takes about 45 s.
+
+**Given** the wishes of `tests/core/clash_wishes.h`: 40 random rules or sizes for each of 11 sketches of 200 shapes, from the generator SplitMix64 with fixed seeds, the same on every system.
+
+**When** each wish is added with `add_rule`.
+
+**Then** the first four wishes of each of ten sketches answer in under 3 s each (not checked in a slow build), with at most 1,000 solves each and no fewer ways out than before #177; the slowest wish of before #177 gives at least 7 ways in under 5 s. The program prints, for all 440, the time of each clash and the sum; at the last run the clashes took 44 s together (0.17 s on average) and one took more than 3 s (4.7 s). That one is the part of C8 that is not met.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: The waiting rule is a row of the list
+verifies: [C9]
+---
+
+Qt Test `ViewportClashTest::theListHasItToo`.
+
+**Given** the two halves in an open sketch, and the list of rules.
+
+**When** 50 is typed for the width, and then Esc is pressed.
+
+**Then** while the card is open the list has one row more, which is marked "not added yet"; after Esc the list is as it was before.
--- a/prose.md
+++ b/prose.md
@@ -2,5 +2,7 @@
 
-Nothing in the sketch has changed at this point. The items are marked red, a card opens beside them, and the new rule waits. The view can still be turned and zoomed. Esc is the same as keeping the old value, and saving the project leaves the waiting rule out.
+Nothing in the sketch has changed at this point. The items are marked red, a card opens beside them, and the new rule waits in the card and as a row in the list; the document never holds it. The view can still be turned and zoomed. Esc is the same as keeping the old value, and saving the project leaves the waiting rule out.
 
 **Rationale.** SRC-15 states it plainly: "HackCAD never blocks silently" and "Nothing changes until one is chosen". The smallest group matters, because a list of every rule in the sketch explains nothing. Sometimes no single rule makes room, for example when an upright side of a rectangle is to be level; then the sentence names what stands against the new rule, and the card names everything that has to go.
+
+**Time.** The card opens when the whole search is done, and the window waits meanwhile. Over 440 random wishes on 11 sketches of 200 shapes (a fixed seed, the same on every system), 261 are clashes: together they take 44 s, which is 0.17 s on average, and 7 take over 1 s, 21 over 0.5 s and 1 over 3 s, the slowest 4.7 s. C8 is therefore met on average and not for the slowest clash, a frame of 544 rules whose whole solve takes 3 s by itself. Issue #177 stays open for it: showing the card at once with its first way and working out the rest beside the window is not built.
 
@@ -12 +14,3 @@
 - TC-4 (GoogleTest): Saving with the card open.
+- TC-5 (GoogleTest): Time of the clashes of the test sketches.
+- TC-6 (Qt Test): The waiting rule is a row of the list.
```
