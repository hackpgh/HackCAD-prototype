---
id: R-SKT-023.CR-3
target: R-SKT-023
kind: revision
version: 0.10.26
date: 2026-12-17
issue: "#177"
summary: "as built (#177): the conflict card opens with the first way out and the other ways are looked for beside the window (R-SKT-023 C8 and TC-7, DLG-SKETCH-03 E7 and S3, A-API-1 P19 views read apart, A-UI-1 the card as LatestJob's second user)"
from: 3990ce5fe4c8
to: 99c9506cdcb3
---

## Clauses

@ meta.design
- [DLG-SKETCH-03.E1, DLG-SKETCH-03.E2, DLG-SKETCH-03.S1, SCR-SKETCH-01.S4]
+ [DLG-SKETCH-03.E1, DLG-SKETCH-03.E2, DLG-SKETCH-03.E7, DLG-SKETCH-03.S1, SCR-SKETCH-01.S4]
@ C8 edit
~ A-SOLV-1 SHOULD have found the sentence, the rules and the [-ways-]{+first way+} out of a clash within 3 s, and within 0.2 s on average, for the clashes of the test sketches of 200 shapes; A-UI-1 shows the card {+with that way at once, and adds the other ways out +}when [-they-]{+A-SOLV-1+} [-are-]{+has+} [-found.-]{+found them beside the window, which does not wait for them.+}

## Files

```diff
--- a/TC-5.md
+++ b/TC-5.md
@@ -6,3 +6,3 @@
 
-GoogleTest `clash_wishes.first_of_each_sketch` and `clash_wishes.slowest_before` (about 7 s in ctest), and for all 440 wishes the program `sketch_clash_wishes`, which is not run by ctest and takes about 45 s.
+GoogleTest `clash_wishes.first_of_each_sketch` and `clash_wishes.slowest_before` (about 7 s in ctest), and for all 440 wishes the program `sketch_clash_wishes`, which is not run by ctest and takes about 70 s.
 
@@ -12,2 +12,2 @@
 
-**Then** the first four wishes of each of ten sketches answer in under 3 s each (not checked in a slow build), with at most 1,000 solves each and no fewer ways out than before #177; the slowest wish of before #177 gives at least 7 ways in under 5 s. The program prints, for all 440, the time of each clash and the sum; at the last run the clashes took 44 s together (0.17 s on average) and one took more than 3 s (4.7 s). That one is the part of C8 that is not met.
+**Then** the first four wishes of each of ten sketches answer in under 3 s each (not checked in a slow build), with at most 1,000 solves each and no fewer ways out than before #177; the slowest wish of before #177 gives at least 7 ways in under 5 s. The program prints, for all 440, the time to the card with its first way and the time of the whole search, and checks that the ways found apart are the same as those found at once; at the last run (#177) the first way took 83 ms on average, 8 clashes over 0.5 s and one more than 3 s (4.7 s), and none differed. That one is the part of C8 that is not met.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: The first way at once, the others beside the window
+verifies: [C4, C8]
+---
+
+GoogleTest `clash_wishes.first_way_at_once_the_others_beside` and `sketch_clash.ways_read_apart`; Qt Test `ViewportClashTest::theOtherWaysComeBeside`.
+
+**Given** a clash with more than one way out: wishes of the test sketches, and the two halves in an open sketch with 50 typed for the width.
+
+**When** the clash is asked for with its first way, and the other ways are read apart, on a copy of the model on another thread.
+
+**Then** the first answer has one way and says more are looked for; the ways read apart are the same, in the same order, as all the ways asked for at once; a stop makes the search end with nothing. On the screen the card opens with one way and "Looking for other ways…", and later has the second way in its menu, with the focus where it was; the document is unchanged until a way is chosen, and choosing Keep new or pressing Esc while the search runs ends it, and nothing comes afterwards.
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 
-**Time.** The card opens when the whole search is done, and the window waits meanwhile. Over 440 random wishes on 11 sketches of 200 shapes (a fixed seed, the same on every system), 261 are clashes: together they take 44 s, which is 0.17 s on average, and 7 take over 1 s, 21 over 0.5 s and 1 over 3 s, the slowest 4.7 s. C8 is therefore met on average and not for the slowest clash, a frame of 544 rules whose whole solve takes 3 s by itself. Issue #177 stays open for it: showing the card at once with its first way and working out the rest beside the window is not built.
+**Time.** The card opens as soon as the sentence, the rules and the first way out are found; the other ways are looked for on a copy of the model beside the window, which the card says in small grey letters until they come, and the window does not wait for them. The ways a card ends with are the same, in the same order, as when they were all found before the card opened. Over 440 random wishes on 11 sketches of 200 shapes (a fixed seed, the same on every system), 261 are clashes. Measured with `sketch_clash_wishes` after #177: the card with its first way takes 20 ms at the median and 83 ms on average, 8 clashes take over 0.5 s, 2 over 1 s and 1 over 3 s, the slowest 4.7 s; all the ways are there 85 ms after the clash at the median, 9.5 s at the slowest. C8 is therefore met on average and not for the slowest clash, a frame of 544 rules whose whole solve, before any way is looked for, takes about 3 s by itself and cannot yet be cut short. Issue #177 stays open for it.
 
@@ -16 +16,2 @@
 - TC-6 (Qt Test): The waiting rule is a row of the list.
+- TC-7 (GoogleTest, Qt Test): The first way at once, the others beside the window.
```
