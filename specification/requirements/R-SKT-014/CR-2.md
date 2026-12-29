---
id: R-SKT-014.CR-2
target: R-SKT-014
kind: correction
version: pending
date: 2026-12-28
issue: "#166"
summary: "as built (#166): the count and place limits of a sketch pattern, how its copies behave and which are refused, and how a pattern is stored in the sketch"
from: 91201a022756
to: 8ee368d0628f
---

## Clauses

@ meta.design
- [SCR-SKETCH-01.E1]
+ [SCR-SKETCH-01.E1, SCR-SKETCH-01.I24, SCR-SKETCH-02.E10]
@ C4 edit
~ A-SOLV-1 MUST count the original in the pattern's count, and accept counts from 1 to [-1000.-]{+1000, with at most 1000 places in a whole pattern.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,3 +6,3 @@
 
-Framework: GoogleTest.
+Framework: GoogleTest, `sketch_pattern.a_grid_follows_its_original`.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,3 +6,3 @@
 
-Framework: GoogleTest.
+Framework: GoogleTest, `sketch_pattern.around_a_centre`.
 
--- a/TC-4.md
+++ b/TC-4.md
@@ -6,3 +6,3 @@
 
-Framework: Qt Test.
+Framework: Qt Test, `viewport_sketch_pattern_test` (`theCountComesFromAParameter`).
 
--- a/TC-5.md
+++ b/TC-5.md
@@ -6,3 +6,3 @@
 
-Framework: GoogleTest.
+Framework: GoogleTest, `sketch_pattern.a_copy_is_broken_out`.
 
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,6 @@
-**Requirement.** Mirror makes a matching copy of the selected items on the other side of a line. Symmetric rules hold the two together, so a change to either side changes both. What ends on the line is used by both sides, so half an outline and its image close. A pattern repeats items in a row, in a grid, or around a centre. The count includes the original and can be 1 to 1000 (an assumed limit). A circular pattern spreads its copies evenly over the given angle, a full circle to start with.
+**Requirement.** Mirror makes a matching copy of the selected items on the other side of a line. Symmetric rules hold the two together, so a change to either side changes both. What ends on the line is used by both sides, so half an outline and its image close. A pattern repeats items in a row, in a grid, or around a centre. The count includes the original and can be 1 to 1000 (an assumed limit). A grid has at most 1000 places in all, and the copies of a pattern are at most 10 000 shapes together. A circular pattern spreads its copies evenly over the given angle, a full circle to start with.
 
 Copies follow the original and are not free on their own: when the original is fully defined, the whole sketch can be. The pattern shows its count as "× 4", and the count and spacing can be parameters. Break link makes one copy independent.
+
+A copy can be used like any other shape: it bounds regions, can be measured and can be named by a rule. It follows its original only, so a rule or a drag never pulls it, and what a rule ties to it moves along. When the count changes, the copies that remain keep their IDs. When an original is removed, its copies go too. Text and copies cannot be repeated.
 
```
