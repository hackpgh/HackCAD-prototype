---
id: R-SKT-031.CR-3
target: R-SKT-031
kind: correction
version: 0.10.27
date: 2026-12-17
issue: "#191"
summary: "as built (#191): the clash time, every way out and the note of a measured size are tested by clash_wishes.cards_in_time, every_way_out_holds and all_440 (with HACKCAD_LONG_TESTS=1) and ViewportDimensionTest::aMeasuredHeightFollows; the known slow clashes and 3/24 without a way out are listed by name"
from: fb29ffbc2727
to: 38df6e476d1e
---

## Clauses

(none)

## Files

```diff
--- a/TC-5.md
+++ b/TC-5.md
@@ -6,3 +6,3 @@
 
-Framework: Qt Test; `ViewportDimensionTest::aMeasuredHeightFollows` for the brackets and `theMenuIsOneStepEach` for the menu. The text of the note is not asserted yet; the Qt Test case of the same name checks only that the size is a reference.
+Framework: Qt Test; `ViewportDimensionTest::aMeasuredHeightFollows` for the brackets and the note, `theMenuIsOneStepEach` for the menu.
 
@@ -12,2 +12,2 @@
 
-**Then** the size is shown as (4.964) in brackets and as a measure, not as a name; after the change it reads (5.541); the hint bar says "The other sizes give 4.964 already, so it only measures"; Make driving on its menu is one undo step.
+**Then** the size is shown as (4.964) in brackets and as a measure, not as a name; after the change it reads (5.541); the hint bar says "The other sizes give (4.964 in) already, so it only measures", the value as the list of rules writes it, in brackets with its unit; Make driving on its menu is one undo step.
```
