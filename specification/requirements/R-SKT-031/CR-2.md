---
id: R-SKT-031.CR-2
target: R-SKT-031
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 974c7716d264
to: fb29ffbc2727
---

## Clauses

@ meta.source
- [F-SKT-8.C7, F-SKT-8.AC4]
+ [F-SKT-8.C7, F-SKT-8.AC4, F-SKT-8.AC9]
@ C8 insert after C7
+ A-UI-1 MUST say in the hint bar "The other sizes give ‹value› already, so it only measures" when a size that the others already give is placed, and show it as a reference in brackets.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: A size that follows from the others
+verifies: [C8, C5]
+---
+
+Framework: Qt Test; `ViewportDimensionTest::aMeasuredHeightFollows` for the brackets and `theMenuIsOneStepEach` for the menu. The text of the note is not asserted yet; the Qt Test case of the same name checks only that the size is a reference.
+
+**Given** the side of a control pod, 6 in deep, 1 1/2 in high at the front, with a slope of 30°, so that the rear height follows.
+
+**When** the rear height is dimensioned with the Dimension tool and Enter is pressed, and then the depth is changed to 7 in.
+
+**Then** the size is shown as (4.964) in brackets and as a measure, not as a name; after the change it reads (5.541); the hint bar says "The other sizes give 4.964 already, so it only measures"; Make driving on its menu is one undo step.
--- a/prose.md
+++ b/prose.md
@@ -3,2 +3,4 @@
 The right-click menu turns one kind into the other. A reference made driving keeps its present number; if that cannot hold together with the other rules, the conflict card opens. While something is dragged, the values that change are shown live.
+
+A size that the other sizes already give is placed as a reference at once, with a note in the hint bar that says so; Make driving on its menu is one choice and one undo step.
 
@@ -12 +14,2 @@
 - TC-4 (GoogleTest): Change the kind.
+- TC-5 (Qt Test): A size that follows from the others.
```
