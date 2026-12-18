---
id: R-FEAT-018.CR-1
target: R-FEAT-018
kind: correction
version: 0.14.5
date: 2026-12-18
issue: "#43"
summary: "as built (#43): the middle plane is a body's; Mirror's words are its description and card; the notices are quoted; TC-2 of R-FEAT-035 uses blocks; the tests are named"
from: 994b0263a7df
to: a4593f7044f6
---

## Clauses

@ C6 edit
~ A-EVAL-1 MUST unite copies of bodies that touch into one body with Merge, and keep bodies that do not touch separate with [-a-]{+the+} [-notice.-]{+notice "These bodies do not touch, so they stay separate."+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -12,2 +12,4 @@
 
-**Then** there is one body of 126 × 84 mm, then of 168 × 84 mm; with 50 mm there are 8 bodies and the notice "These bodies do not touch, so they stay separate".
+**Then** there is one body of 126 × 84 mm, then of 168 × 84 mm; with 50 mm there are 8 bodies and the notice "These bodies do not touch, so they stay separate.".
+
+Test: `pattern_test` `a_baseplate_from_a_cell`; in the window `viewport_pattern_test` `aGridSaysHowMany` and `mergedCopiesThatStayApart`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** the compartments are 39.95 mm wide, then three of 26.233 mm (± 0.001), then one of 81.1 mm with the step built and no error.
+
+Test: `pattern_test` `fit_evenly`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -13 +13,3 @@
 **Then** the angles are 0, 90, 180, 270°, then 0, 30, 60, 90°; on the path the holes are 25 mm apart.
+
+Test: `pattern_test` `around_an_axis_and_along_a_path`.
--- a/TC-4.md
+++ b/TC-4.md
@@ -12,2 +12,4 @@
 
-**Then** five holes are made and one copy is reported as missing the body; then four, with the others in place; the last three counts give code bad_count.
+**Then** five holes are made and the step says "1 copy does not touch the part."; then four, with the others in place; the last three counts give code bad_count.
+
+Test: `pattern_test` `copies_that_miss_or_are_skipped`.
--- a/TC-5.md
+++ b/TC-5.md
@@ -13 +13,3 @@
 **Then** all four holes are Ø7.
+
+Test: `pattern_test` `copies_follow_the_original`.
```
