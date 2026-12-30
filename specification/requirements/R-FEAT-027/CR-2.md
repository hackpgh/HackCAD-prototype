---
id: R-FEAT-027.CR-2
target: R-FEAT-027
kind: correction
version: pending
date: 2026-12-30
issue: "#381"
summary: "as built (#381): every number of a drawing's curves is checked, one limit for the work of style sheets, attributes and copies in SVG files"
from: 95306e12b5b0
to: 2d45c6081666
---

## Clauses

@ C9 insert after C8
+ A-XCH-1 MUST refuse a drawing in which any number of a curve is not finite or is 1,000,000 mm or more, with the reason.
@ C10 insert after C9
+ A-XCH-1 MUST refuse an SVG file whose style sheets, attributes and repeated parts together need more than 200,000,000 letters of work, with the reason; a rule counts each time it is looked for or used, and the limit is HackCAD's own, from measurements (#381).

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,15 @@
+---
+id: TC-5
+title: Numbers that cannot be kept
+verifies: [C6, C9]
+---
+
+GoogleTest.
+
+**Given** SVG and DXF files whose curves have control points, weights or sizes that are not finite or are too large, and 800 variants of two good files in which a fixed seed replaces numbers by absurd ones.
+
+**When** each is read.
+
+**Then** each file of the first kind is refused with "This file has numbers that are too large to be a drawing.", and each variant is refused with a reason or can be read again from what the project keeps. A number that is as good as 0 is no reason to refuse a file.
+
+Automated: core tests `Drawing.numbers_that_are_not_finite_are_refused` and `Drawing.absurd_numbers_are_refused_or_can_be_read_back`.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,15 @@
+---
+id: TC-6
+title: Small files that ask for much work
+verifies: [C10]
+---
+
+GoogleTest.
+
+**Given** an SVG file with 19,000 rules for one class and 20,000 elements of that class, and files in which an element with a very long transform, style, class, path or comment is used 20,000 times.
+
+**When** each is read.
+
+**Then** each is refused with "This drawing takes too long to read: its style sheet is too large, or it repeats its parts too often."; drawings with 20,000 shapes styled as Illustrator and Inkscape do it, and one part used 50,000 times, are read.
+
+Automated: core tests `Drawing.work_for_styles_and_copies_has_one_limit` and `Drawing.large_drawings_with_ordinary_styles_are_read`.
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
+**As built (#381).** Every number of a curve is checked, also control points and weights, so a drawing that is accepted can always be read again from the project. The work for style sheets, attributes and parts that are used many times counts towards one limit. The limit of 200,000,000 letters is our own, from measurements on one Mac on 2026-12-30: files made to reach it are refused after at most 1.5 s of computing time, a 47 MB drawing with 24,000 shapes and 1,000 classes stays below it, and none of the 3,550 drawing files that come with Inkscape is refused for it. Rules of a style sheet beyond the first 20,000 are not used.
+
 **Rationale.** Members bring artwork from Illustrator and Inkscape, and it usually arrives at the wrong size (SRC-26#p15). Shared files must not be able to run anything (SRC-15#p58).
```
