---
id: R-SKT-023.CR-5
target: R-SKT-023
kind: clarification
version: 0.10.28
date: 2026-12-17
issue: "#221"
summary: "as built (#221): audit of the clean-ups #179-#189, #177, #191, #217 and the known gaps #218-#220"
from: 62c4401fed46
to: b434d90301a5
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 
-**Time.** The card opens as soon as the sentence, the rules and the first way out are found; the other ways are looked for on a copy of the model beside the window, which the card says in small grey letters until they come, and the window does not wait for them. The ways a card ends with are the same, in the same order, as when they were all found before the card opened. Over 440 random wishes on 11 sketches of 200 shapes (a fixed seed, the same on every system), 261 are clashes. Measured with `sketch_clash_wishes` after #177: the card with its first way takes 20 ms at the median and 83 ms on average, 8 clashes take over 0.5 s, 2 over 1 s and 1 over 3 s, the slowest 4.7 s; all the ways are there 85 ms after the clash at the median, 9.5 s at the slowest. C8 is therefore met on average and not for the slowest clash, a frame of 544 rules whose whole solve, before any way is looked for, takes about 3 s by itself and cannot yet be cut short. Issue #177 stays open for it.
+**Time.** The card opens as soon as the sentence, the rules and the first way out are found; the other ways are looked for on a copy of the model beside the window, which the card says in small grey letters until they come, and the window does not wait for them. The ways a card ends with are the same, in the same order, as when they were all found before the card opened. Over 440 random wishes on 11 sketches of 200 shapes (a fixed seed, the same on every system), 261 are clashes. Measured with `sketch_clash_wishes` after #177: the card with its first way takes 20 ms at the median and 83 ms on average, 8 clashes take over 0.5 s, 2 over 1 s and 1 over 3 s, the slowest 4.7 s; all the ways are there 85 ms after the clash at the median, 9.5 s at the slowest. C8 is therefore met on average and not for the slowest clash, a frame of 544 rules whose whole solve, before any way is looked for, takes about 3 s by itself and cannot yet be cut short. The 8 slow clashes are named in the tests (`wishes::SLOW`, TC-5), which fail when another clash takes more than 1 s or the average passes 0.2 s in an optimised build. Issue #177 stays open for the slowest.
 
```
