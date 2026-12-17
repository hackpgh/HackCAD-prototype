---
id: R-SKT-023.CR-6
target: R-SKT-023
kind: correction
version: 0.10.29
date: 2026-12-17
issue: "#191"
summary: "as built (#191): TC-5 multiplies the limits by how many times slower the computer runs (timing::slower()), counts every card in the mean, holds the known slow cards to 3 s and does not judge times in the simulator"
from: b434d90301a5
to: fc2f00a4b20d
---

## Clauses

(none)

## Files

```diff
--- a/TC-5.md
+++ b/TC-5.md
@@ -12,2 +12,2 @@
 
-**Then** in an optimised build (not judged in a slow one) the cards take less than 0.2 s on average, and no card that is not on the list takes more than 1 s; each one on the list is printed with its time now and at #191, and one under 0.5 s is printed as one that may leave the list. Of the first four wishes of each sketch (27 clashes, among them 10/0) the mean was 68 ms; of all 440 (261 clashes) 83 ms, the slowest 10/14 with 4.7 s, the one clash over 3 s: that is the part of C8 that is not met. The first four wishes of each of ten sketches also answer in under 3 s each with at most 1,000 solves each and no fewer ways out than before #177; the slowest wish of before #177 gives at least 7 ways in under 5 s; the program checks that the ways found apart are the same as those found at once.
+**Then** in an optimised build (not judged in a slow one, nor in the iPadOS simulator) the cards take less than 0.2 s on average, all of them counted, no card that is not on the list takes more than 1 s, and no card on the list more than 3 s unless it took more already at #191 (10/14); each one on the list is printed with its time now and at #191, and one under 0.5 s is printed as one that may leave the list. These limits hold on the computer where they were measured, a recent Mac; on a slower one each is multiplied by how many times slower it runs (`timing::slower()`, at least 1): the median of 9 runs of a fixed piece of work that uses no code of HackCAD (`timing::calibration_ms()`, Gaussian elimination and small allocations, 4.0 ms on that Mac) over those 4.0 ms. The test prints the factor and the limits it used. GitHub's Mac takes about three times as long for the cards (10/0 in 2.4 s), its Linux twice, its Windows 1.75 times; the efficiency cores of the Mac (`taskpolicy -c background`) take 2.9 times as long for the cards and 2.9 to 3.9 times for the calibration. A core made three times slower fails on the Mac (mean 233 ms over 212 ms), four times slower fails on its efficiency cores too (786 ms over 719 ms). Of the first four wishes of each sketch (27 clashes, among them 10/0) the mean was 68 ms; of all 440 (261 clashes) 83 ms, the slowest 10/14 with 4.7 s, the one clash over 3 s: that is the part of C8 that is not met. The first four wishes of each of ten sketches also answer in under 3 s each with at most 1,000 solves each and no fewer ways out than before #177; the slowest wish of before #177 gives at least 7 ways in under 5 s; the program checks that the ways found apart are the same as those found at once.
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 
-**Time.** The card opens as soon as the sentence, the rules and the first way out are found; the other ways are looked for on a copy of the model beside the window, which the card says in small grey letters until they come, and the window does not wait for them. The ways a card ends with are the same, in the same order, as when they were all found before the card opened. Over 440 random wishes on 11 sketches of 200 shapes (a fixed seed, the same on every system), 261 are clashes. Measured with `sketch_clash_wishes` after #177: the card with its first way takes 20 ms at the median and 83 ms on average, 8 clashes take over 0.5 s, 2 over 1 s and 1 over 3 s, the slowest 4.7 s; all the ways are there 85 ms after the clash at the median, 9.5 s at the slowest. C8 is therefore met on average and not for the slowest clash, a frame of 544 rules whose whole solve, before any way is looked for, takes about 3 s by itself and cannot yet be cut short. The 8 slow clashes are named in the tests (`wishes::SLOW`, TC-5), which fail when another clash takes more than 1 s or the average passes 0.2 s in an optimised build. Issue #177 stays open for the slowest.
+**Time.** The card opens as soon as the sentence, the rules and the first way out are found; the other ways are looked for on a copy of the model beside the window, which the card says in small grey letters until they come, and the window does not wait for them. The ways a card ends with are the same, in the same order, as when they were all found before the card opened. Over 440 random wishes on 11 sketches of 200 shapes (a fixed seed, the same on every system), 261 are clashes. Measured with `sketch_clash_wishes` after #177: the card with its first way takes 20 ms at the median and 83 ms on average, 8 clashes take over 0.5 s, 2 over 1 s and 1 over 3 s, the slowest 4.7 s; all the ways are there 85 ms after the clash at the median, 9.5 s at the slowest. C8 is therefore met on average and not for the slowest clash, a frame of 544 rules whose whole solve, before any way is looked for, takes about 3 s by itself and cannot yet be cut short. The 8 slow clashes are named in the tests (`wishes::SLOW`, TC-5), which fail when another clash takes more than 1 s, one of them more than 3 s that did not before, or the average passes 0.2 s in an optimised build; on a computer slower than the Mac where these times were measured, each limit is multiplied by how many times slower it runs a fixed piece of work. Issue #177 stays open for the slowest.
 
```
