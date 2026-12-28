---
id: R-FEAT-029.CR-1
target: R-FEAT-029
kind: correction
version: pending
date: 2026-12-27
issue: "#80"
summary: "as built (#80): engraved scales and the distance between their rules"
from: 9cd5c5d0ed54
to: e2c0d6dd11d1
---

## Clauses

@ meta.design
- [SCR-MODEL-14.E6, SCR-MODEL-14.E7, SCR-MODEL-14.E8]
+ [SCR-MODEL-14.E6, SCR-MODEL-14.E7, SCR-MODEL-14.E8, SCR-MODEL-14.E10]
@ C7 insert after C6
+ A-EVAL-1 MUST put the two rules of the fence scale as far apart as the face allows, 24 in at most, and accept another distance.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -3,3 +3,3 @@
 title: Fence scale
-verifies: [C1, C2, C4, C5]
+verifies: [C1, C2, C4, C5, C7]
 ---
@@ -13 +13,3 @@
 **Then** there are two rules with 31 ticks and the numbers 0 to 7 each; the tick for 7 1/2 lies 190.500 mm (± 0.001) behind the bit centre; the depth is 0.508 mm; tops of the numbers point to the back; everything moves by 1 in.
+
+Automated: core test `artwork.a_fence_scale_follows_the_bit_opening`, which also has C6 and C7; shell test `viewport_artwork_test`, `aFenceScale`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** there are 301 ticks and 31 numbers; ticks at 10 mm are longer than those at 5, and these longer than the others; the rule appears and disappears.
+
+Automated: core tests `artwork.a_ruler_of_300_mm` and, for the left-right rule, `artwork.a_fence_scale_follows_the_bit_opening`; shell test `viewport_artwork_test`, `aRuler`.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
 **Requirement.** A scale is made from a zero point, a direction, a length, a distance between ticks and one between numbers. Whole units have the longest ticks, halves shorter ones, the rest the shortest. Every tick is placed from zero, so small errors do not add up. The Fence scale preset for router tables is ready to use: the member clicks the bit opening and gets two rules from front to back, one at each end of the fence. They are 7 1/2 in long with a tick every 1/4 in, a number every inch and 0.02 in deep. Zero is the centre of the bit, and the numbers are upright for someone standing at the front. A rule from left to right can be added. The scales follow the opening when it is moved.
+
+**As built (#80).** The distance between the two rules can be typed; 24 in, the length of a usual fence, is the most that is chosen by itself. The lines are 0.5 mm wide. The longest ticks are 0.4 of the distance between numbers, from 4 to 10 mm; the half ones three quarters and the rest half of that. Numbers are 2.5 to 5 mm high. These sizes are HackCAD's own, no published source was found. A scale without a zero point stands in the middle of the face. The place of a scale is typed in numbers, not as a formula. A scale has 2000 ticks at most.
 
```
